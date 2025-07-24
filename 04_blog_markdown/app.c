#include <nerack.h>
#include <http.h>
#include <sqlite.h>

module(){
  sqlite(
    "blog_db",
    "file:blog.db?mode=rwc",
    migrations("create_posts_table"),
    seeds("posts_seed")
  );

  http("home", "/",
    get(
      sql_query({"blog_db", "get_posts", "posts"}),
      html("home", "home_s"),
      http_response("home_s")
    )
  );

  // A post: the page includes the partial post.md, which holds the Markdown
  // body from the database and renders as HTML. An unknown slug is a 404,
  // answered by 404.html.
  http("post", "/posts/:slug",
    get(
      validate({"input:slug", slug_valid}),
      sql_query({"blog_db", "get_post", "post", .error_on_empty = true}),
      html("post_page", "post_s"),
      http_response("post_s")
    )
  );

  // The about page includes about.md, a Markdown file with no data.
  http("about", "/about",
    get(
      html("about_page", "about_s"),
      http_response("about_s")
    )
  );

  // The posts as JSON, for a feed reader or another app, rendered by posts.json.
  http("posts_json", "/posts.json",
    get(
      sql_query({"blog_db", "get_posts", "posts"}),
      json("posts", "posts_j"),
      http_response("posts_j", .mime = mime_json)
    )
  );
}
