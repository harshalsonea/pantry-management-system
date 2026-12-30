CREATE DATABASE IF NOT EXISTS s27_pantry_test;
USE s27_pantry_test;
CREATE TABLE IF NOT EXISTS settings (
    id INT PRIMARY KEY, day_no INT NOT NULL CHECK(day_no BETWEEN 1 AND 1000000)
) ENGINE=InnoDB;
INSERT IGNORE INTO settings VALUES (1,1);
CREATE TABLE IF NOT EXISTS products (
    id INT AUTO_INCREMENT PRIMARY KEY, code VARCHAR(25) NOT NULL UNIQUE,
    unit VARCHAR(25) NOT NULL
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS lots (
    id INT AUTO_INCREMENT PRIMARY KEY, product_id INT NOT NULL,
    batch_code VARCHAR(40) NOT NULL, expires_day INT NOT NULL CHECK(expires_day BETWEEN 1 AND 1000000),
    units INT NOT NULL CHECK(units >= 0), version INT NOT NULL DEFAULT 1,
    UNIQUE(product_id,batch_code), FOREIGN KEY(product_id) REFERENCES products(id),
    INDEX(product_id,expires_day,id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS requests (
    id INT AUTO_INCREMENT PRIMARY KEY, request_key INT NOT NULL UNIQUE,
    product_id INT NOT NULL, wanted INT NOT NULL CHECK(wanted > 0),
    found INT NOT NULL CHECK(found >= 0), state ENUM('RESERVED','ISSUED','SHORTFALL','CANCELLED') NOT NULL,
    day_no INT NOT NULL, deadline INT NOT NULL,
    FOREIGN KEY(product_id) REFERENCES products(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS picks (
    request_id INT NOT NULL, lot_id INT NOT NULL, units INT NOT NULL CHECK(units > 0),
    PRIMARY KEY(request_id,lot_id), FOREIGN KEY(request_id) REFERENCES requests(id),
    FOREIGN KEY(lot_id) REFERENCES lots(id)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS movements (
    id INT AUTO_INCREMENT PRIMARY KEY, lot_id INT NOT NULL,
    kind ENUM('RECEIPT','ISSUE','EXPIRED') NOT NULL, quantity INT NOT NULL CHECK(quantity > 0),
    day_no INT NOT NULL, request_id INT NULL,
    FOREIGN KEY(lot_id) REFERENCES lots(id), FOREIGN KEY(request_id) REFERENCES requests(id),
    UNIQUE(request_id,lot_id,kind)
) ENGINE=InnoDB;
CREATE TABLE IF NOT EXISTS corrections (
    id INT AUTO_INCREMENT PRIMARY KEY, lot_id INT NOT NULL,
    old_expiry INT NOT NULL, new_expiry INT NOT NULL, day_no INT NOT NULL,
    FOREIGN KEY(lot_id) REFERENCES lots(id)
) ENGINE=InnoDB;
USE s27_pantry_test;
INSERT IGNORE INTO products(id,code,unit) VALUES
(1,'RICE','packet'),(2,'DAL','packet'),(3,'BISCUITS','packet');
