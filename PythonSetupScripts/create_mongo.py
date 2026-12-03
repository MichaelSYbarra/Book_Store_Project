# Mongo DB database creation scripts
import os
from pathlib import Path
from datetime import datetime, timezone
from decimal import Decimal
from uuid import UUID

from dotenv import load_dotenv
from pymongo import MongoClient, ASCENDING, DESCENDING
from bson.decimal128 import Decimal128


# --------------------------------------------------
# CONFIGURATION
# --------------------------------------------------

load_dotenv(Path(__file__).with_name(".env"))

MONGO_URI = os.getenv("MONGO_URI", "mongodb://localhost:27017/")

DATABASE_NAME = "bookstore"

# A fixed UUID makes this sample book easy to reference
# from MySQL order items.
HOBBIT_ID = str(UUID("550e8400-e29b-41d4-a716-446655440000"))


# --------------------------------------------------
# CONNECT TO MONGODB
# --------------------------------------------------

client = MongoClient(MONGO_URI)

# MongoDB creates the database when we first write data.
db = client[DATABASE_NAME]

books = db["books"]
reviews = db["reviews"]


# --------------------------------------------------
# CREATE INDEXES
# --------------------------------------------------

# Make book searches by title and author more efficient.
books.create_index([("title", ASCENDING)])
books.create_index([("author", ASCENDING)])

# Quickly retrieve reviews for a particular book.
reviews.create_index([
    ("book_id", ASCENDING),
    ("created_at", DESCENDING)
])

# One review per customer per book.
reviews.create_index(
    [("book_id", ASCENDING), ("user_id", ASCENDING)],
    unique=True
)


# --------------------------------------------------
# INSERT SAMPLE BOOK
# --------------------------------------------------

now = datetime.now(timezone.utc)

hobbit = {
    "_id": HOBBIT_ID,
    "title": "The Hobbit",
    "author": "J.R.R. Tolkien",
    "price": Decimal128(Decimal("19.99")),
    "available_copies": 25,

    # These are cached summary values.
    "average_rating": Decimal128(Decimal("0.00")),
    "review_count": 0,

    "created_at": now,
    "updated_at": now
}

# $setOnInsert means rerunning this script won't
# reset the inventory or overwrite existing book data.
result = books.update_one(
    {"_id": HOBBIT_ID},
    {"$setOnInsert": hobbit},
    upsert=True
)

if result.upserted_id:
    print("Inserted sample book: The Hobbit")
else:
    print("The Hobbit already exists; existing data preserved.")


# --------------------------------------------------
# DISPLAY RESULT
# --------------------------------------------------

saved_book = books.find_one({"_id": HOBBIT_ID})

print("\nMongoDB setup completed!")
print(f"Database: {DATABASE_NAME}")
print(f"Books collection: {books.count_documents({})} books")
print(f"Reviews collection: {reviews.count_documents({})} reviews")
print("\nSample book:")
print(saved_book)

client.close()
