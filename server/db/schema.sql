CREATE TABLE IF NOT EXISTS accounts (
  account_id CHAR(64) NOT NULL PRIMARY KEY,
  wrapped_key BYTEA,
  wrap_salt BYTEA,
  verifier CHAR(64),
  created_at BIGINT NOT NULL,
  updated_at BIGINT NOT NULL
);

CREATE TABLE IF NOT EXISTS records (
  account_id CHAR(64) NOT NULL,
  record_id CHAR(36) NOT NULL,
  ciphertext BYTEA,
  nonce BYTEA,
  updated_at BIGINT NOT NULL,
  deleted BOOLEAN NOT NULL DEFAULT FALSE,
  PRIMARY KEY (account_id, record_id)
);

CREATE INDEX IF NOT EXISTS idx_records_sync ON records (account_id, updated_at);
