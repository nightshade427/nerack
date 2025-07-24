# The guestbook with its seed: the welcome entry, a signature, and a
# signature missing its name. Run by tests/run.sh against `nerack test`.
GET http://localhost:3001/
HTTP 200
[Asserts]
body contains "Welcome to the guestbook"

POST http://localhost:3001/
Origin: http://localhost:3001
[FormParams]
name: Ada
message: Hello from the tests
HTTP 302

GET http://localhost:3001/
HTTP 200
[Asserts]
body contains "Hello from the tests"

POST http://localhost:3001/
Origin: http://localhost:3001
[FormParams]
name:
message: no name
HTTP 400
[Asserts]
body contains "tell us who you are"
body contains "no name"
