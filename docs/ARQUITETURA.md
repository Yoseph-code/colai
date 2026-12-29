# Arquitetura do Colaí

## Princípios

- **Sem servidor central**: os aparelhos se encontram e falam direto.
  Na rede local isso é 100% verdade. Pela internet, a conexão direta é
  sempre a primeira tentativa; um relay opcional (criptografado, sem ler
  o conteúdo) só entra como plano B quando os roteadores bloqueiam.
- **Qualquer máquina**: PC, celular e servidor, em qualquer sistema
  operacional. Por isso o núcleo é C++20 sem dependências pesadas, e cada
  plataforma ganha uma casca fina (CLI hoje; desktop/celular depois)
  chamando o mesmo núcleo.
- **Código visível, direitos reservados**: o código-fonte pode ser lido
  e estudado, mas copiar, usar, modificar ou distribuir exige autorização
  prévia do autor (ver LICENSE).

## Peças

| Peça | v0.1 (atual) | Rumo |
|---|---|---|
| Descoberta local | Broadcast UDP | mDNS/DNS-SD + broadcast como reserva |
| Transporte | TCP direto | QUIC (multiplexação, retomada, migração de rede) |
| Segurança | — (rede confiável) | Criptografia ponta a ponta, identidade Ed25519 por aparelho, pareamento por QR/código |
| Transferência | Arquivo em blocos, `.part` + rename, sem sobrescrever | Retomada por blocos com hash, pastas, mensagens, área de transferência |
| Internet | — | Hole punching UDP; relay opcional criptografado |

## Protocolo v0.1 (provisório)

Descoberta (UDP, porta 47821):

- `COLAI_DISCOVER_V1` → broadcast de quem procura
- `COLAI_PEER_V1 <nome> <porta-tcp>` → resposta de quem está visível

Transferência (TCP, porta 47820):

```
COLAI_FILE_V1\n
<nome-do-arquivo>\n
<tamanho-em-bytes>\n
<bytes do arquivo>
```

Resposta: `OK <bytes>` ou `ERR <motivo>`.

O nome recebido é sempre reduzido ao nome final (sem caminho) antes de
gravar — nunca confiar em nome que veio da rede.
