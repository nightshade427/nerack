select slug, title, body, published_on
from posts
where slug = {{slug}};
