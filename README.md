# Colaí

Transferência de arquivos e mensagens **direto entre aparelhos**, sem depender de servidor.
PC, celular ou servidor — qualquer sistema operacional, desde que tenha o Colaí instalado:
os aparelhos se encontram sozinhos na rede e trocam direto um com o outro.

> Estado atual: **MVP v0.1** — descoberta na rede local + envio de arquivo entre
> computadores, em C++20, sem dependências externas. Ainda **sem criptografia**:
> use apenas em rede local confiável.

## Como testar (autor e pessoas autorizadas)

Compile (Windows, Linux ou macOS, precisa de CMake e um compilador C++20):

```sh
cmake -B build
cmake --build build --config Release
```

No aparelho que vai **receber**:

```sh
./build/colai serve
```

No aparelho que vai **enviar**, veja quem está por perto e envie:

```sh
./build/colai peers
./build/colai send 192.168.0.10 arquivo.pdf
```

O arquivo chega na pasta `recebidos/` do outro aparelho, sem sobrescrever
arquivo existente e sem deixar arquivo pela metade se a conexão cair.

## Como funciona (v0.1)

- **Descoberta**: `colai peers` manda um broadcast UDP na rede local;
  quem está com `colai serve` responde com nome e porta.
- **Transferência**: conexão TCP direta entre os dois aparelhos,
  arquivo em blocos de 64 KB, com confirmação de recebimento.
- Nenhum servidor no meio, nenhuma conta, nenhum upload para nuvem.

## Rumo do projeto

1. ✅ Descoberta na rede local + envio de arquivo (CLI)
2. Criptografia ponta a ponta + identidade de cada aparelho + pareamento por QR/código
3. Retomada de transferência interrompida, pastas e mensagens de texto
4. Transferência pela internet (conexão direta com hole punching; relay opcional só como plano B)
5. Apps com interface: desktop e celular, chamando o mesmo núcleo em C++

Detalhes em [docs/ARQUITETURA.md](docs/ARQUITETURA.md).

## Apoie o projeto

Se você quer apoiar o desenvolvimento do Colaí, pode contribuir pelo
botão **Sponsor** deste repositório (GitHub Sponsors).

## Licença

**Todos os direitos reservados.** O código-fonte está visível apenas
para leitura e estudo. Não é permitido copiar, clonar, executar,
modificar, distribuir ou usar o código para qualquer finalidade
comercial ou lucrativa sem autorização prévia e por escrito do autor.
Detalhes no arquivo [LICENSE](LICENSE).
