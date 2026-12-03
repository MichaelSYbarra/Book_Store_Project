
import requests
import mysql.connector

username = "SteelManagerAccount"
password = "Momoka298845"

user_id = requests.post(
    "http://localhost:8080/api/auth/register",
    json={"username": username, "password": password, "name": "Test Manager"}
).json()["user"]["id"]


db = mysql.connector.connect(
    host="localhost", user="admin", password="298845",
    database="application_auth"
)
cursor = db.cursor()
cursor.execute("UPDATE Users SET role='MANAGER' WHERE id=%s", (user_id,))
db.commit()

print(f"Username: {username}\nPassword: {password}")

cursor.close()
db.close()
