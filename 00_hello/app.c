#include <nerack.h>
#include <http.h>

module(){
  text_template("hello",
    "hello {{name}}"
  );
  http("home", "/",
    .get = {
      validate({"input:name", not_empty_valid, .default_value = "world"}),
      text("hello", "hello"),
      http_response("hello", .mime = mime_text)
    }
  );
}
