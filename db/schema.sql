-- Schema for optional Postgres persistence (see README).
-- The app also runs this DDL itself on startup; this file is for
-- docker-compose init and for hosted Postgres (e.g. Supabase SQL editor).
-- Ids are assigned by the app (single instance), hence no SERIAL/IDENTITY.

CREATE TABLE IF NOT EXISTS products (
    id          BIGINT PRIMARY KEY,
    sku         TEXT NOT NULL UNIQUE,
    name        TEXT NOT NULL,
    price_cents BIGINT NOT NULL CHECK (price_cents >= 0),
    stock       BIGINT NOT NULL CHECK (stock >= 0)
);
