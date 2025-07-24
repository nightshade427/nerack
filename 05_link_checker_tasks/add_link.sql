insert into links(url)
values({{url}})
on conflict(url) do update set status = 'checking';
