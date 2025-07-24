# The link added is the app's own home page, so check_link's http_fetch()
# reaches the app under test: no request leaves the machine, and the link
# checks out.
POST http://localhost:3001/
Origin: http://localhost:3001
[FormParams]
url: http://localhost:3001/
HTTP 302

# The check runs in the background: retried until it has.
GET http://localhost:3001/
[Options]
retry: 20
retry-interval: 250
HTTP 200
[Asserts]
body contains "http://localhost:3001/"
xpath "string(//li[@class='ok']/span)" == "ok"

POST http://localhost:3001/
Origin: http://localhost:3001
[FormParams]
url: not a url
HTTP 400
[Asserts]
body contains "must be a web address"
