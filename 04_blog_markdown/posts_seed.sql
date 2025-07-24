insert into posts(slug, title, summary, body, published_on) values
('hello-markdown', 'Hello, Markdown', 'Posts are Markdown, kept in the database.',
'Each post''s body is **Markdown**, stored in the `posts` table and rendered by `markdown()`.

- lists
- *emphasis* and `code`
- [links](https://commonmark.org)

```c
markdown("post", "post_md")
```', '2026-11-01'),
('templates-and-files', 'Templates and files', 'Pages are files beside app.c.',
'The layout, the pages, and the queries are files beside `app.c`: `layout.html`, `post.md`, `get_post.sql`.
The stylesheet is in `public/`, linked through the `public:` helper, so browsers cache it until it changes.', '2026-11-15');
