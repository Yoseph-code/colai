#pragma once

#include <cstdint>
#include <cstring>
#include <string>

// Criptografia em repouso do Colaí (sem dependência externa):
// ChaCha20 (RFC 8439) + HMAC-SHA256 (encrypt-then-MAC), com chaves
// de cifra e de autenticação derivadas separadas da chave-mestra.
// Formato do blob: nonce(12) || ciphertext || tag HMAC(32).
namespace colai::crypto {

inline uint32_t load32(const uint8_t *p)
{
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16)
        | (uint32_t(p[3]) << 24);
}
inline void store32(uint8_t *p, uint32_t v)
{
    p[0] = uint8_t(v); p[1] = uint8_t(v >> 8);
    p[2] = uint8_t(v >> 16); p[3] = uint8_t(v >> 24);
}
inline uint32_t rotl(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }

inline void quarterRound(uint32_t s[16], int a, int b, int c, int d)
{
    s[a] += s[b]; s[d] ^= s[a]; s[d] = rotl(s[d], 16);
    s[c] += s[d]; s[b] ^= s[c]; s[b] = rotl(s[b], 12);
    s[a] += s[b]; s[d] ^= s[a]; s[d] = rotl(s[d], 8);
    s[c] += s[d]; s[b] ^= s[c]; s[b] = rotl(s[b], 7);
}

// ChaCha20: key 32 bytes, nonce 12 bytes, contador inicial 1.
inline std::string chacha20(const std::string &key, const std::string &nonce,
                            const std::string &data)
{
    static const char *kConstants = "expand 32-byte k";
    uint32_t state[16];
    for (int i = 0; i < 4; ++i)
        state[i] = load32(reinterpret_cast<const uint8_t *>(kConstants) + i * 4);
    for (int i = 0; i < 8; ++i)
        state[4 + i] = load32(reinterpret_cast<const uint8_t *>(key.data()) + i * 4);
    state[12] = 1;
    for (int i = 0; i < 3; ++i)
        state[13 + i] = load32(reinterpret_cast<const uint8_t *>(nonce.data()) + i * 4);

    std::string out = data;
    size_t offset = 0;
    while (offset < data.size()) {
        uint32_t work[16];
        std::memcpy(work, state, sizeof(work));
        for (int round = 0; round < 10; ++round) {
            quarterRound(work, 0, 4, 8, 12);
            quarterRound(work, 1, 5, 9, 13);
            quarterRound(work, 2, 6, 10, 14);
            quarterRound(work, 3, 7, 11, 15);
            quarterRound(work, 0, 5, 10, 15);
            quarterRound(work, 1, 6, 11, 12);
            quarterRound(work, 2, 7, 8, 13);
            quarterRound(work, 3, 4, 9, 14);
        }
        uint8_t block[64];
        for (int i = 0; i < 16; ++i)
            store32(block + i * 4, work[i] + state[i]);
        const size_t chunk = data.size() - offset < 64 ? data.size() - offset : 64;
        for (size_t i = 0; i < chunk; ++i)
            out[offset + i] = char(uint8_t(data[offset + i]) ^ block[i]);
        offset += chunk;
        ++state[12];
    }
    return out;
}

} // namespace colai::crypto
