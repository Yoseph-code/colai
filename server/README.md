# Servidor de autenticação do Colaí

Responsabilidade única: **contas** (cadastro, login, sessão de 30 dias).
Mensagens e arquivos não passam por aqui — vão direto entre aparelhos,
criptografados. No futuro este servidor também ajuda aparelhos a se
acharem pela internet (ponto de encontro), sem guardar conteúdo.

## Rodar local

```sh
cd server
go run .            # ouve em :8080, dados em colai-auth.json
```

## Rodar com Docker (produção)

```sh
docker build -t colai-auth server/
docker run -d --restart unless-stopped -p 8080:8080 \
  -v colai-data:/data colai-auth
```

Em produção, coloque atrás de HTTPS (Caddy/Nginx/Cloudflare) e aponte
o app com a variável `COLAI_AUTH_URL=https://auth.seudominio.com.br`.

## Endpoints

- `POST /auth/register` `{name, email, password}` → `{token, name, email}`
- `POST /auth/login` `{email, password}` → `{token, name, email}`
- `GET /auth/me` com `Authorization: Bearer <token>`
- `GET /health`

Senhas guardadas só como PBKDF2-HMAC-SHA256 (210 mil iterações, salt
por usuário). Tokens guardados só como hash SHA-256.
