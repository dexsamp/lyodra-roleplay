-- LYODRA ROLEPLAY - skema database MySQL/MariaDB
-- Import: mysql -u root -p < database.sql

CREATE DATABASE IF NOT EXISTS lyodra_rp CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
USE lyodra_rp;

CREATE TABLE IF NOT EXISTS accounts (
    id          INT AUTO_INCREMENT PRIMARY KEY,
    username    VARCHAR(24)  NOT NULL UNIQUE,
    password    VARCHAR(64)  NOT NULL,
    admin       TINYINT      NOT NULL DEFAULT 0,
    level       INT          NOT NULL DEFAULT 1,
    xp          INT          NOT NULL DEFAULT 0,
    money       BIGINT       NOT NULL DEFAULT 5000,
    bank        BIGINT       NOT NULL DEFAULT 0,
    job         VARCHAR(24)  NOT NULL DEFAULT 'Unemployed',
    skin        INT          NOT NULL DEFAULT 0,
    jailed      TINYINT      NOT NULL DEFAULT 0,
    wanted      TINYINT      NOT NULL DEFAULT 0,
    created_at  TIMESTAMP    DEFAULT CURRENT_TIMESTAMP,
    last_login  TIMESTAMP    DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS vehicles (
    id        INT AUTO_INCREMENT PRIMARY KEY,
    owner_id  INT NOT NULL,
    model     INT NOT NULL,
    color1    INT NOT NULL DEFAULT 1,
    color2    INT NOT NULL DEFAULT 1,
    CONSTRAINT fk_vehicle_owner FOREIGN KEY (owner_id) REFERENCES accounts(id) ON DELETE CASCADE
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS houses (
    id        INT PRIMARY KEY,
    owner_id  INT    NOT NULL DEFAULT 0,
    locked    TINYINT NOT NULL DEFAULT 1,
    price     BIGINT NOT NULL DEFAULT 25000
) ENGINE=InnoDB;

-- 8 rumah, harus cocok dengan MAX_HOUSES di lyodra/core.inc
INSERT IGNORE INTO houses (id, owner_id, locked, price) VALUES
(1, 0, 1, 25000),
(2, 0, 1, 40000),
(3, 0, 1, 55000),
(4, 0, 1, 70000),
(5, 0, 1, 85000),
(6, 0, 1, 100000),
(7, 0, 1, 120000),
(8, 0, 1, 150000);
