# The empty_book scenario: its empty welcome_seed.sql leaves the seed out,
# so the guestbook starts with no entries.
GET http://localhost:3001/
HTTP 200
[Asserts]
body contains "No entries yet"
body not contains "Welcome to the guestbook"
