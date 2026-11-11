from flask import Flask
import mysql.connector

app = Flask(__name__)

# Connect to MySQL
db = mysql.connector.connect(
    host="localhost",
    user="admin",
    password="298845"
)

cursor = db.cursor()

cursor.execute("""CREATE DATABASE IF NOT EXISTS application_auth;

USE application_auth;

CREATE TABLE IF NOT EXISTS Users (
    id BIGINT AUTO_INCREMENT PRIMARY KEY,

    username VARCHAR(50) NOT NULL UNIQUE,

    password_hash VARCHAR(255) NOT NULL,

    name VARCHAR(100) NOT NULL,

    role ENUM('CUSTOMER', 'MANAGER')
        NOT NULL DEFAULT 'CUSTOMER'
);""")

cursor.execute("""CREATE TABLE IF NOT EXISTS sessions(
    token_hash CHAR(64) PRIMARY KEY,

    user_id BIGINT NOT NULL,

    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    expires_at TIMESTAMP NOT NULL,

    revoked_at TIMESTAMP NULL,

    FOREIGN KEY (user_id)
        REFERENCES Users(id)
        ON DELETE CASCADE
);""")

cursor.close()
print("Full File ran, indicative of success.")