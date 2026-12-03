
# Connects to MySQL and create a database for the orders.
# Seperating the databases to not have order data and auth data in the same database and to
# keep the java auth server and the pythonflask more seperate and only communicate via the endpoints.
# Note to self: Write in report that this is a security measure against database leaks, if the order
# info database is comprimised that doesn't automatically comprimise sensitive customer information.

import os
import mysql.connector
from dotenv import load_dotenv
from pathlib import Path

# Load this folder's .env file
load_dotenv(Path(__file__).with_name(".env"))

MYSQL_HOST = os.getenv("MYSQL_HOST")
MYSQL_PORT = int(os.getenv("MYSQL_PORT", "3306"))
MYSQL_USER = os.getenv("MYSQL_USER")
MYSQL_PASSWORD = os.getenv("MYSQL_PASSWORD")
MYSQL_DATABASE = os.getenv("MYSQL_ORDERS_DATABASE")

if not MYSQL_DATABASE:
    raise ValueError("MYSQL_ORDERS_DATABASE is missing from .env")


def setup_database():
    # Connect to the MySQL server, not the authentication database
    connection = mysql.connector.connect(
        host=MYSQL_HOST,
        port=MYSQL_PORT,
        user=MYSQL_USER,
        password=MYSQL_PASSWORD
    )

    cursor = connection.cursor()

    try:
        # Create the dedicated orders database
        cursor.execute(
            f"CREATE DATABASE IF NOT EXISTS `{MYSQL_DATABASE}`"
        )

        cursor.execute(f"USE `{MYSQL_DATABASE}`")

        # Create Orders table
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS Orders (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,
                customer_id BIGINT NOT NULL,

                status ENUM('PENDING', 'PAID')
                    NOT NULL DEFAULT 'PENDING',

                total_price DECIMAL(10,2) NOT NULL,

                created_at TIMESTAMP
                    DEFAULT CURRENT_TIMESTAMP,

                updated_at TIMESTAMP
                    DEFAULT CURRENT_TIMESTAMP
                    ON UPDATE CURRENT_TIMESTAMP
            ) ENGINE=InnoDB
        """)

        # Create OrderItems table
        cursor.execute("""
            CREATE TABLE IF NOT EXISTS OrderItems (
                id BIGINT AUTO_INCREMENT PRIMARY KEY,

                order_id BIGINT NOT NULL,

                book_id CHAR(36) NOT NULL,

                book_title VARCHAR(255) NOT NULL,

                quantity INT NOT NULL,

                unit_price DECIMAL(10,2) NOT NULL,

                line_total DECIMAL(10,2) NOT NULL,

                CONSTRAINT fk_orderitems_order
                    FOREIGN KEY (order_id)
                    REFERENCES Orders(id)
                    ON DELETE CASCADE,

                CONSTRAINT uq_order_book
                    UNIQUE (order_id, book_id),

                CONSTRAINT chk_order_quantity
                    CHECK (quantity > 0)
            ) ENGINE=InnoDB
        """)

        connection.commit()

        print(f"Database '{MYSQL_DATABASE}' created successfully.")
        print("Orders table created successfully.")
        print("OrderItems table created successfully.")

    except Exception:
        connection.rollback()
        raise

    finally:
        cursor.close()
        connection.close()


if __name__ == "__main__":
    setup_database()
