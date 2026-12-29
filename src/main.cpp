// Colaí — transferência direta entre aparelhos, sem servidor no meio.
// MVP v0.1: descoberta na rede local (UDP broadcast) + envio de arquivo (TCP).
// Ainda sem criptografia: use apenas em rede local confiável.

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_t = SOCKET;
constexpr socket_t kInvalidSocket = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
using socket_t = int;
constexpr socket_t kInvalidSocket = -1;
#endif

namespace fs = std::filesystem;

namespace {

constexpr std::uint16_t kDefaultPort = 47820;       // TCP (transferência)
constexpr std::uint16_t kDiscoveryOffset = 1;       // UDP = porta TCP + 1
constexpr const char* kDiscoverMagic = "COLAI_DISCOVER_V1";
constexpr const char* kPeerMagic = "COLAI_PEER_V1";
constexpr const char* kFileMagic = "COLAI_FILE_V1";
constexpr std::size_t kChunkSize = 64 * 1024;

// ---------------------------------------------------------------- sockets

struct NetInit {
  NetInit() {
#ifdef _WIN32
    WSADATA wsa{};
    ok_ = WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
#else
    ok_ = true;
#endif
  }
  ~NetInit() {
#ifdef _WIN32
    if (ok_) WSACleanup();
#endif
  }
  bool ok() const { return ok_; }

 private:
  bool ok_ = false;
};

struct Socket {
  socket_t fd = kInvalidSocket;
  Socket() = default;
  explicit Socket(socket_t f) : fd(f) {}
  Socket(const Socket&) = delete;
  Socket& operator=(const Socket&) = delete;
  Socket(Socket&& other) noexcept : fd(std::exchange(other.fd, kInvalidSocket)) {}
  Socket& operator=(Socket&& other) noexcept {
    if (this != &other) {
      reset();
      fd = std::exchange(other.fd, kInvalidSocket);
    }
    return *this;
  }
  ~Socket() { reset(); }
  void reset() {
    if (fd != kInvalidSocket) {
#ifdef _WIN32
      closesocket(fd);
#else
      ::close(fd);
#endif
      fd = kInvalidSocket;
    }
  }
  bool valid() const { return fd != kInvalidSocket; }
};

bool sendAll(socket_t fd, const void* data, std::size_t size) {
  const auto* p = static_cast<const char*>(data);
  while (size > 0) {
    const int chunk = static_cast<int>(std::min<std::size_t>(size, 1 << 20));
    const int sent = ::send(fd, p, chunk, 0);
    if (sent <= 0) return false;
    p += sent;
    size -= static_cast<std::size_t>(sent);
  }
  return true;
}

bool sendLine(socket_t fd, const std::string& line) {
  const std::string out = line + "\n";
  return sendAll(fd, out.data(), out.size());
}

// Lê uma linha (até '\n') byte a byte. Simples e suficiente para o cabeçalho.
std::optional<std::string> readLine(socket_t fd, std::size_t maxLen = 4096) {
  std::string line;
  char c = 0;
  while (line.size() < maxLen) {
    const int n = ::recv(fd, &c, 1, 0);
    if (n <= 0) return std::nullopt;
    if (c == '\n') {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      return line;
    }
    line.push_back(c);
  }
  return std::nullopt;
}

void setRecvTimeout(socket_t fd, int seconds) {
#ifdef _WIN32
  DWORD ms = static_cast<DWORD>(seconds * 1000);
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&ms), sizeof(ms));
#else
  timeval tv{};
  tv.tv_sec = seconds;
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

std::string localHostname() {
  std::array<char, 256> buf{};
  if (::gethostname(buf.data(), static_cast<int>(buf.size())) == 0) return buf.data();
  return "aparelho";
}

std::string humanSize(std::uint64_t bytes) {
  const char* units[] = {"B", "KB", "MB", "GB", "TB"};
  double value = static_cast<double>(bytes);
  int unit = 0;
  while (value >= 1024.0 && unit < 4) {
    value /= 1024.0;
    ++unit;
  }
  char buf[64];
  std::snprintf(buf, sizeof(buf), unit == 0 ? "%.0f %s" : "%.1f %s", value, units[unit]);
  return buf;
}

// Só o nome final do arquivo, sem caminho — nunca confiar no nome que veio da rede.
std::optional<std::string> safeFilename(const std::string& raw) {
  const std::string name = fs::path(raw).filename().string();
  if (name.empty() || name == "." || name == "..") return std::nullopt;
  return name;
}

fs::path uniquePath(const fs::path& dir, const std::string& filename) {
  fs::path candidate = dir / filename;
  if (!fs::exists(candidate)) return candidate;
  const fs::path p(filename);
  const std::string stem = p.stem().string();
  const std::string ext = p.extension().string();
  for (int i = 1;; ++i) {
    candidate = dir / (stem + " (" + std::to_string(i) + ")" + ext);
    if (!fs::exists(candidate)) return candidate;
  }
}

// ---------------------------------------------------------------- comandos

void printHelp() {
  std::cout
      << "Colaí 0.1.0 — transferência direta entre aparelhos, sem servidor\n\n"
      << "Uso:\n"
      << "  colai serve [--port N] [--dir PASTA] [--name NOME]\n"
      << "      Fica visível na rede local e recebe arquivos.\n"
      << "  colai peers [--timeout SEGUNDOS]\n"
      << "      Lista os aparelhos com Colaí na rede local.\n"
      << "  colai send <ip-ou-host> <arquivo> [--port N]\n"
      << "      Envia um arquivo direto para o outro aparelho.\n";
}

struct Options {
  std::uint16_t port = kDefaultPort;
  fs::path dir = "recebidos";
  std::string name;
  int timeout = 3;
  std::vector<std::string> positional;
};

std::optional<Options> parseOptions(int argc, char** argv, int start) {
  Options opt;
  for (int i = start; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* flag) -> std::optional<std::string> {
      if (i + 1 >= argc) {
        std::cerr << "Falta valor para " << flag << "\n";
        return std::nullopt;
      }
      return argv[++i];
    };
    if (arg == "--port") {
      auto v = next("--port");
      if (!v) return std::nullopt;
      opt.port = static_cast<std::uint16_t>(std::stoi(*v));
    } else if (arg == "--dir") {
      auto v = next("--dir");
      if (!v) return std::nullopt;
      opt.dir = *v;
    } else if (arg == "--name") {
      auto v = next("--name");
      if (!v) return std::nullopt;
      opt.name = *v;
    } else if (arg == "--timeout") {
      auto v = next("--timeout");
      if (!v) return std::nullopt;
      opt.timeout = std::stoi(*v);
    } else {
      opt.positional.push_back(arg);
    }
  }
  return opt;
}

void handleIncoming(Socket conn, const fs::path& dir) {
  setRecvTimeout(conn.fd, 30);
  const auto magic = readLine(conn.fd);
  const auto rawName = readLine(conn.fd);
  const auto rawSize = readLine(conn.fd);
  if (!magic || *magic != kFileMagic || !rawName || !rawSize) {
    sendLine(conn.fd, "ERR cabecalho invalido");
    return;
  }
  const auto filename = safeFilename(*rawName);
  std::uint64_t size = 0;
  try {
    size = std::stoull(*rawSize);
  } catch (...) {
    sendLine(conn.fd, "ERR tamanho invalido");
    return;
  }
  if (!filename) {
    sendLine(conn.fd, "ERR nome invalido");
    return;
  }

  std::error_code ec;
  fs::create_directories(dir, ec);
  const fs::path finalPath = uniquePath(dir, *filename);
  const fs::path partPath = finalPath.string() + ".part";

  std::ofstream out(partPath, std::ios::binary | std::ios::trunc);
  if (!out) {
    sendLine(conn.fd, "ERR nao consegui criar o arquivo");
    return;
  }

  std::cout << "Recebendo " << *filename << " (" << humanSize(size) << ")...\n";
  std::array<char, kChunkSize> buffer{};
  std::uint64_t received = 0;
  while (received < size) {
    const std::size_t want =
        static_cast<std::size_t>(std::min<std::uint64_t>(buffer.size(), size - received));
    const int n = ::recv(conn.fd, buffer.data(), static_cast<int>(want), 0);
    if (n <= 0) break;
    out.write(buffer.data(), n);
    received += static_cast<std::uint64_t>(n);
  }
  out.close();

  if (received != size) {
    fs::remove(partPath, ec);
    sendLine(conn.fd, "ERR transferencia incompleta");
    std::cout << "Transferência incompleta de " << *filename << ", descartada.\n";
    return;
  }
  fs::rename(partPath, finalPath, ec);
  if (ec) {
    sendLine(conn.fd, "ERR nao consegui finalizar o arquivo");
    return;
  }
  sendLine(conn.fd, "OK " + std::to_string(received));
  std::cout << "Recebido: " << finalPath.string() << " (" << humanSize(received) << ")\n";
}

int cmdServe(const Options& opt) {
  const std::string name = opt.name.empty() ? localHostname() : opt.name;
  const std::uint16_t discoveryPort = static_cast<std::uint16_t>(opt.port + kDiscoveryOffset);

  // Descoberta: responde broadcast UDP com nome + porta TCP.
  std::thread discovery([&] {
    Socket udp(::socket(AF_INET, SOCK_DGRAM, 0));
    if (!udp.valid()) return;
    int yes = 1;
    setsockopt(udp.fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(discoveryPort);
    if (::bind(udp.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return;
    std::array<char, 512> buf{};
    while (true) {
      sockaddr_in from{};
#ifdef _WIN32
      int fromLen = sizeof(from);
#else
      socklen_t fromLen = sizeof(from);
#endif
      const int n = ::recvfrom(udp.fd, buf.data(), static_cast<int>(buf.size() - 1), 0,
                               reinterpret_cast<sockaddr*>(&from), &fromLen);
      if (n <= 0) continue;
      buf[static_cast<std::size_t>(n)] = '\0';
      if (std::string(buf.data()) != kDiscoverMagic) continue;
      const std::string reply =
          std::string(kPeerMagic) + " " + name + " " + std::to_string(opt.port);
      ::sendto(udp.fd, reply.data(), static_cast<int>(reply.size()), 0,
               reinterpret_cast<sockaddr*>(&from), fromLen);
    }
  });
  discovery.detach();

  Socket server(::socket(AF_INET, SOCK_STREAM, 0));
  if (!server.valid()) {
    std::cerr << "Não consegui criar o socket.\n";
    return 1;
  }
  int yes = 1;
  setsockopt(server.fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(opt.port);
  if (::bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
      ::listen(server.fd, 16) != 0) {
    std::cerr << "Não consegui escutar na porta " << opt.port
              << " (já tem outro Colaí rodando?)\n";
    return 1;
  }

  std::cout << "Colaí visível como \"" << name << "\" na porta " << opt.port
            << ". Arquivos vão para " << opt.dir.string() << "/. Ctrl+C para sair."
            << std::endl;
  while (true) {
    Socket conn(::accept(server.fd, nullptr, nullptr));
    if (!conn.valid()) continue;
    std::thread(handleIncoming, std::move(conn), opt.dir).detach();
  }
}

int cmdPeers(const Options& opt) {
  const std::uint16_t discoveryPort = static_cast<std::uint16_t>(opt.port + kDiscoveryOffset);
  Socket udp(::socket(AF_INET, SOCK_DGRAM, 0));
  if (!udp.valid()) {
    std::cerr << "Não consegui criar o socket.\n";
    return 1;
  }
  int yes = 1;
  setsockopt(udp.fd, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&yes), sizeof(yes));
  setRecvTimeout(udp.fd, 1);

  sockaddr_in broadcast{};
  broadcast.sin_family = AF_INET;
  broadcast.sin_port = htons(discoveryPort);
  broadcast.sin_addr.s_addr = INADDR_BROADCAST;
  const int sentBroadcast =
      ::sendto(udp.fd, kDiscoverMagic, static_cast<int>(std::strlen(kDiscoverMagic)), 0,
               reinterpret_cast<sockaddr*>(&broadcast), sizeof(broadcast));
  // Broadcast nem sempre volta para a própria máquina; pergunta direto também.
  sockaddr_in local = broadcast;
  local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  const int sentLocal =
      ::sendto(udp.fd, kDiscoverMagic, static_cast<int>(std::strlen(kDiscoverMagic)), 0,
               reinterpret_cast<sockaddr*>(&local), sizeof(local));
  if (sentBroadcast < 0 && sentLocal < 0) {
    std::cerr << "Não consegui enviar a busca na rede local "
                 "(firewall bloqueando UDP?).\n";
    return 1;
  }

  std::map<std::string, std::string> found;  // ip:porta -> nome
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(opt.timeout);
  std::array<char, 512> buf{};
  while (std::chrono::steady_clock::now() < deadline) {
    sockaddr_in from{};
#ifdef _WIN32
    int fromLen = sizeof(from);
#else
    socklen_t fromLen = sizeof(from);
#endif
    const int n = ::recvfrom(udp.fd, buf.data(), static_cast<int>(buf.size() - 1), 0,
                             reinterpret_cast<sockaddr*>(&from), &fromLen);
    if (n <= 0) continue;
    buf[static_cast<std::size_t>(n)] = '\0';
    const std::string msg(buf.data());
    const std::string prefix = std::string(kPeerMagic) + " ";
    if (msg.rfind(prefix, 0) != 0) continue;
    const std::string rest = msg.substr(prefix.size());
    const auto space = rest.rfind(' ');
    if (space == std::string::npos) continue;
    const std::string peerName = rest.substr(0, space);
    const std::string peerPort = rest.substr(space + 1);
    char ip[INET_ADDRSTRLEN] = {};
    inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
    found[std::string(ip) + ":" + peerPort] = peerName;
  }

  if (found.empty()) {
    std::cout << "Nenhum aparelho com Colaí encontrado na rede local.\n"
              << "No outro aparelho, rode: colai serve\n";
    return 0;
  }
  std::cout << "Aparelhos por perto:\n";
  for (const auto& [address, peerName] : found) {
    std::cout << "  " << peerName << "  (" << address << ")\n";
  }
  return 0;
}

int cmdSend(const Options& opt) {
  if (opt.positional.size() != 2) {
    std::cerr << "Uso: colai send <ip-ou-host> <arquivo> [--port N]\n";
    return 1;
  }
  const std::string& host = opt.positional[0];
  const fs::path file = opt.positional[1];

  std::error_code ec;
  const auto size = fs::file_size(file, ec);
  if (ec) {
    std::cerr << "Não consegui ler " << file.string() << "\n";
    return 1;
  }
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    std::cerr << "Não consegui abrir " << file.string() << "\n";
    return 1;
  }

  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo* result = nullptr;
  if (getaddrinfo(host.c_str(), std::to_string(opt.port).c_str(), &hints, &result) != 0) {
    std::cerr << "Não consegui resolver " << host << "\n";
    return 1;
  }
  Socket conn;
  for (addrinfo* ai = result; ai != nullptr; ai = ai->ai_next) {
    Socket candidate(::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol));
    if (!candidate.valid()) continue;
    if (::connect(candidate.fd, ai->ai_addr, static_cast<int>(ai->ai_addrlen)) == 0) {
      conn = std::move(candidate);
      break;
    }
  }
  freeaddrinfo(result);
  if (!conn.valid()) {
    std::cerr << "Não consegui conectar em " << host << ":" << opt.port
              << ". O outro aparelho está com `colai serve` rodando?\n";
    return 1;
  }
  setRecvTimeout(conn.fd, 30);

  const std::string filename = file.filename().string();
  if (!sendLine(conn.fd, kFileMagic) || !sendLine(conn.fd, filename) ||
      !sendLine(conn.fd, std::to_string(size))) {
    std::cerr << "Falha ao enviar o cabeçalho.\n";
    return 1;
  }

  std::cout << "Enviando " << filename << " (" << humanSize(size) << ") para " << host << "...\n";
  std::array<char, kChunkSize> buffer{};
  std::uint64_t sent = 0;
  int lastPercent = -1;
  while (in) {
    in.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const auto read = static_cast<std::size_t>(in.gcount());
    if (read == 0) break;
    if (!sendAll(conn.fd, buffer.data(), read)) {
      std::cerr << "\nConexão caiu durante o envio.\n";
      return 1;
    }
    sent += read;
    const int percent = size == 0 ? 100 : static_cast<int>(sent * 100 / size);
    if (percent != lastPercent) {
      lastPercent = percent;
      std::cout << "\r  " << percent << "%  (" << humanSize(sent) << ")" << std::flush;
    }
  }
  std::cout << "\n";

  const auto reply = readLine(conn.fd);
  if (reply && reply->rfind("OK", 0) == 0) {
    std::cout << "Pronto, o outro aparelho confirmou o recebimento.\n";
    return 0;
  }
  std::cerr << "O outro aparelho respondeu: " << (reply ? *reply : std::string("sem resposta"))
            << "\n";
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  NetInit net;
  if (!net.ok()) {
    std::cerr << "Falha ao inicializar a rede.\n";
    return 1;
  }
  if (argc < 2) {
    printHelp();
    return 0;
  }
  const std::string command = argv[1];
  if (command == "--help" || command == "-h" || command == "help") {
    printHelp();
    return 0;
  }
  if (command == "--version" || command == "-v") {
    std::cout << "colai 0.1.0\n";
    return 0;
  }
  const auto opt = parseOptions(argc, argv, 2);
  if (!opt) return 1;
  if (command == "serve") return cmdServe(*opt);
  if (command == "peers") return cmdPeers(*opt);
  if (command == "send") return cmdSend(*opt);

  std::cerr << "Comando desconhecido: " << command << "\n\n";
  printHelp();
  return 1;
}
