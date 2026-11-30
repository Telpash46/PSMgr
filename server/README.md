# passwdmgr sync server

Serverless Node.js API for the C++ password manager. The client sends only
ciphertext; the server stores wrapped keys, salts, verifiers and encrypted
records and never sees plaintext or master keys.

## Local setup

1. `npm install`
2. Copy `.env.example` to `.env` and set `DATABASE_URL` to a `postgres://` URL
   (add `?sslmode=disable` only for a local non-TLS PostgreSQL), plus
   `DATABASE_SSL_CA` and `ALLOWED_ORIGIN`.
   Load the variables into your shell (or use `node --env-file=.env ...`).
3. `npm run migrate` — optional; creates the `accounts` and `records` tables.
   The API also creates them automatically on first use.
4. `npm start` — serves `/api/health`, `/api/account`, `/api/records` on
   `http://localhost:3000` (override with `PORT`).

## Vercel

Deploy the `server/` directory with `vercel` (run `vercel` from inside `server/`). Node.js 22 is selected through
`engines` in `package.json`; do **not** set a `runtime` in `vercel.json` (modern Vercel CLI rejects it). Set these
environment variables in the Vercel project settings (they are not committed):

- `DATABASE_URL` — the Aiven PostgreSQL URL (`postgres://…`), required.
- `DATABASE_SSL_CA` — optional Aiven CA PEM file path or inline PEM contents.
  Aiven requires TLS. With a CA set, the certificate is verified; without it,
  `sslmode=require` only encrypts. Use `sslmode=verify-ca`/`verify-full` to
  verify via the system trust store. Add `?sslmode=disable` only for local testing.
- `ALLOWED_ORIGIN` — CORS origin, `*` by default.

Tables are created automatically on the first request, so a separate migration
step is not required. `npm run migrate` remains available for explicit setup.
