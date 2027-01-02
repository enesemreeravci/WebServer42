# Webserv: what was fixed and added

This file lists every change made to the project after commit `48ed5a1`, and explains
the problem, the fix and the reason. Use it to review the code and to prepare the evaluation.

**Contents**

1. [Summary](#1-summary)
2. [Build](#2-build)
3. [Event loop and connections](#3-event-loop-and-connections)
4. [CGI](#4-cgi)
5. [HTTP parser](#5-http-parser)
6. [Routing and configuration](#6-routing-and-configuration)
7. [Static files, uploads and errors](#7-static-files-uploads-and-errors)
8. [Bonus: cookies and sessions](#8-bonus-cookies-and-sessions)
9. [Bonus: multiple CGI types](#9-bonus-multiple-cgi-types)
10. [New files](#10-new-files)
11. [How it was tested](#11-how-it-was-tested)
12. [Still to do](#12-still-to-do)
13. [Questions an evaluator may ask](#13-questions-an-evaluator-may-ask)

## 1. Summary

The most serious problems, which could have failed the project:

| # | Problem | Result before | Section |
|---|---|---|---|
| 1 | `make` failed with clang | No executable | 2 |
| 2 | Client disconnects during a CGI | Read outside a vector, possible crash | 3.1 |
| 3 | Out of memory, or a temporary file error | The whole server stopped | 3.2 |
| 4 | CGI timeout | Zombie processes | 4.1 |
| 5 | Script closes its stdin | 100% CPU | 4.2 |
| 6 | `DELETE /uploads/../index.html` | Deleted the home page | 6.1 |
| 7 | Incomplete request | Client waited forever | 3.4 |
| 8 | `error_page`, `autoindex`, `upload_store` | Read from the config, never used | 7 |

## 2. Build

**Problem:** clang rejects double parentheses around `==` when `-Werror` is used.

```cpp
if((written == -1))   // before: error
if(written == -1)     // after
```

**Where:** `src/cgi/CgiHandler.cpp`. Both lines were later removed by fix 4.2.

## 3. Event loop and connections

Everything here is in `src/network/Server.cpp`, with connection state in `src/network/Client.cpp`.

### 3.1 Out-of-bounds access when a client disconnects during a CGI

**Problem:** `_fds` holds the client socket and its two CGI pipes. When the client left, up to
three entries were removed, but the loop counter `monitoredCount` went down by only one. The
loop then read past the end of the vector.

**Fix:** `handleEvents()` compares with `_fds.size()` on every turn, so it is always correct:

```cpp
for (size_t i = 0; i < _fds.size(); )
```

If the current entry is removed, `i` does not move, because the next entry is now at the same
index. New entries have `revents == 0`, so they wait for the next `poll()`.

### 3.2 One bad request could stop the server

**Problem:** exceptions such as `std::bad_alloc` were only caught in `main()`, after the loop had ended.

**Fix:** `handleEvents()` catches exceptions for each entry. Only that client is removed and the
server continues. The subject says the program must not crash, even without memory.

### 3.3 Connections were never closed

**Problem:** responses said `Connection: close`, but the socket stayed open.

**Fix:** `writeClient()` closes the connection once the full response is sent.

**Special case, draining:** if we refuse a large body with 413, the client is still sending.
Closing immediately could destroy our response before the client reads it. So we ignore the
incoming data for at most 3 seconds (`DRAIN_TIMEOUT`), then close.

### 3.4 Requests could hang forever

**Problem:** a client that sent half a request stayed connected without limit.

**Fix:** `checkTimeouts()` checks every client. After 30 seconds without activity
(`CLIENT_TIMEOUT`), a partial request gets **408**, and a silent client is closed.

### 3.5 A signal could stop the server

**Problem:** `poll()` returns -1 when a signal interrupts it, for example Ctrl-Z followed by
`fg`. The server treated this as a fatal error.

**Fix:** the loop continues, and `g_running` decides when to stop.

### 3.6 Data received while answering

**Problem:** data sent after the request was stored without limit.

**Fix:** it is read and ignored. There is one request per connection.

## 4. CGI

Files: `src/cgi/CgiHandler.cpp` and `src/network/Server.cpp`.

### 4.1 Zombie processes

**Problem:** on timeout the child received `SIGTERM`, but nobody called `waitpid()`. A script
can also ignore `SIGTERM` and keep running.

**Fix:** the child receives `SIGKILL`, which cannot be ignored. Its pid goes in `_pendingReap`,
and `reapKilledChildren()` collects it with `waitpid(..., WNOHANG)`, which never blocks.

### 4.2 100% CPU when a script closes its stdin

**Problem:** after a failed `write()`, the pipe stayed in `poll()`, which reported it again immediately.

**Fix:** if `write()` or `read()` fails on a CGI pipe, the pipe is closed. `errno` is not checked,
because the subject forbids it after a read or write.

### 4.3 Sockets and pipes leaked into the scripts

**Problem:** a script inherited the server's sockets and the pipes of other scripts. Another
script could then wait for an end of file that never came.

**Fix:** `Utils::setCloseOnExec()` sets `FD_CLOEXEC`, so the system closes them at `execve()`.

### 4.4 Environment and smaller fixes

- **Headers:** values containing a comma were cut, for example `User-Agent`. They are now complete.
- **`SERVER_NAME`:** no longer contains the port.
- **`SCRIPT_FILENAME`:** is now relative to the script's directory, because the child calls `chdir()`.
- **`SIGPIPE`:** is ignored by the server but restored to its default for the script.
- **Missing script:** returns **404** instead of 502.
- **Invalid output or crash:** returns **502** with the configured error page.

## 5. HTTP parser

File: `src/http/HttpParser.cpp`.

| Problem | Fix |
|---|---|
| A URL ending in an encoded character (`?a=%20`) got 400 | The check now accepts a complete `%XX` at the end |
| `/uploads/` got 400 | A final `/` is accepted |
| A first line received in small pieces got 400 | The parser waits for the full line |
| A `;` inside a chunked body corrupted it | Only a `;` on the chunk size line starts an extension |
| Chunks of 4096 bytes or more were refused | The limit is now the body limit |
| The chunked body limit could wrap around and be bypassed | Checked before the subtraction |
| The body limit was always 1 MB | It uses `client_max_body_size` |
| `Expect: 100-continue` got 400 | Accepted; the client sends the body after a short wait |

`parserException` now carries a status code, so errors are accurate:

| Code | Meaning |
|---|---|
| 400 | Invalid request |
| 413 | Body too large |
| 414 | URL too long |
| 431 | Headers too large |
| 501 | Unknown method, for example `PUT` |
| 505 | Unsupported HTTP version |

In `src/http/HttpMessage.cpp`, the temporary body file now has explicit permissions (`0600`),
and a copied message no longer has an uninitialised `_instance`.

## 6. Routing and configuration

Files: `src/config/Router.cpp` and `src/config/ConfigParser.cpp`.

### 6.1 Permission bypass with `..`

**Problem:** `/uploads/../index.html` starts with `/uploads`, so it used the rules of `/uploads`,
where `DELETE` is allowed. The file that was deleted was `www/index.html`.

**Fix:** `cleanUrlPath()` decodes `%XX` and resolves `..` **before** the location is chosen. The
path becomes `/index.html`, where `DELETE` is refused with 405. A path that goes above the root gets 400.

### 6.2 Route `root`

**Problem:** with `location /kapouet { root /tmp/www; }`, the server searched `/tmp/www/kapouet/...`.

**Fix:** as in the subject, `/kapouet/pouic` is now `/tmp/www/pouic`. This applies only when the
location has its own `root`. A root inherited from the server block keeps the full path.

### 6.3 Interface and port

**Problem:** in `listen 127.0.0.1:8080`, the address was ignored.

**Fix:** each `host:port` pair gets its own socket on that address. If it cannot be opened, the
error is printed.

## 7. Static files, uploads and errors

This code is now in `src/http/StaticHandler.cpp`. Error pages are built by
`Server::buildErrorResponse()`.

- **Content type:** chosen from the file extension. Everything was `text/html` before.
- **Directories:** `/uploads` redirects to `/uploads/`. Then the server uses the index file, or a
  listing if `autoindex` is on, or returns 403.
- **File names:** decoded, so `my%20file.txt` is saved as `my file.txt`. Names are escaped in listings.
- **Uploads:** saved in `upload_store`. A new file gives 201, a replaced file gives 200.
- **`DELETE`:** only removes regular files. Success gives 204 with no body.
- **Error pages:** `error_page` is used, with a built-in page if none is configured.
- **405:** includes the `Allow` header, which lists the accepted methods.

> **Behaviour change:** a `POST` to a location without `upload_store` now gives 403. Before, it
> could overwrite any file of the website. CGI and session routes are not affected.

## 8. Bonus: cookies and sessions

Code: `include/session/` and `src/session/`. Demo page: `/session.html`.

| File | Role |
|---|---|
| `Cookie.cpp` | Reads `Cookie:` and builds `Set-Cookie:` |
| `SessionManager.cpp` | Creates, finds, expires and deletes sessions |
| `SessionHandler.cpp` | Answers the requests |

Enable it in the configuration file:

```nginx
location /session {
    allowed_methods GET POST DELETE;
    session on;
}
```

| Request | Action |
|---|---|
| `GET /session` | Shows the session and counts the visit |
| `POST /session` with `username=name` | Logs in |
| `DELETE /session` | Logs out |

**Design choices**

- The cookie contains only a random ID from `/dev/urandom`. The data stays on the server.
- The ID changes at login, so an ID known before login becomes useless (session fixation).
- An unknown ID sent by a client is never accepted. The server creates a new one.
- `HttpOnly` stops JavaScript from reading the cookie. `SameSite=Lax` stops other sites from
  sending it with their `POST` requests.
- A session expires after 30 minutes without a request. There are at most 10,000 sessions, and
  they are lost when the server stops.
- There is no password, because this is a demonstration.

## 9. Bonus: multiple CGI types

Extensions and interpreters are matched by position:

```nginx
cgi_ext  .py .php;
cgi_pass /usr/bin/python3 /usr/bin/php-cgi;
```

If the two lists have different lengths, the server refuses to start. `php-cgi` must be
installed. It also needs `REDIRECT_STATUS=200` in its environment, which `buildEnv()` adds.
Demo: `/cgi-bin/hello.php?name=Ann`.

## 10. New files

| File | Purpose |
|---|---|
| `include/session/`, `src/session/` | Sessions |
| `include/http/StaticHandler.hpp`, `src/http/StaticHandler.cpp` | Static files, uploads, deletion |
| `config/multi.conf`, `www2/` | Two websites on ports 8080 and 8081 |
| `www/errors/404.html`, `www/errors/50x.html` | Error pages |
| `www/session.html`, `www/cgi-bin/hello.php` | Bonus demos |

## 11. How it was tested

The project was built with clang and g++ (`-Wall -Wextra -Werror -std=c++98`). Most tests also
ran with AddressSanitizer, UndefinedBehaviorSanitizer and checked containers, with no error reported.

- Status codes, path tricks, 2.5 MB binary upload and download, chunked bodies, and a request
  sent byte by byte
- CGI: disconnection, timeout, script ignoring `SIGTERM`, crash, closed stdin, 60 `POST` requests (20 at a time)
- 5000 requests (50 at a time), with no descriptor leak
- Limited memory: the server kept running and answered again afterwards
- Sessions: login, logout, expiry, maximum number, forged cookies

The parser tests give the same output as before, except for `Expect: 100-continue`, which is now accepted.

**Not tested:** clicking through the pages in a real browser. The test scripts are not in the repository.

Quick checks, with `./webserv config/default.conf` running:

```sh
curl -i http://localhost:8080/nope                                      # 404
curl -i -X DELETE --path-as-is http://localhost:8080/uploads/../index.html  # 405
curl -i --data-binary @Makefile http://localhost:8080/uploads/test.txt  # 201
curl -i -X DELETE http://localhost:8080/uploads/test.txt                # 204
curl -i "http://localhost:8080/cgi-bin/calc.py?a=6&b=7&op=mul"          # 42.0
curl -i -c jar -b jar http://localhost:8080/session                     # run twice: visits goes up
```

## 12. Still to do

- [ ] **README:** add the required first line with the logins, Description, Instructions, and how AI was used.
- [ ] **Form uploads:** `multipart/form-data` (`curl -F`, HTML forms) is saved with its form headers, not
      as the file alone. `/upload.html` and `curl --data-binary` work.
- [ ] **Browser test:** open every page and try every button.
- [ ] **`fcntl()`:** `Utils::setNonBlocking()` uses `F_GETFL`, which is not in the list of allowed flags
      in the subject's macOS section. Decide whether to remove it.
- [ ] **`www/cgi.html`:** the preview uses `innerHTML`, so HTML returned by a script can run code in the page.
- [ ] **`www/cgi-bin/calc.py`:** `Content-Length` counts characters, not bytes. This is harmless with its
      current output.

## 13. Questions an evaluator may ask

**Where is the only `poll()`?**
In `Server::run()`. It watches the listening sockets, the clients and the CGI pipes, for reading and writing.

**What happens when `recv()` or `send()` returns -1 or 0?**
For `recv()`, both remove the client. For `send()`, -1 removes the client, and 0 means we try again
after the next `poll()`. `errno` is never used to decide.

**How does the server stay available while a CGI runs?**
The script is a separate process. Its pipes are non-blocking and go through the same `poll()`.

**How does a CGI know that the body is finished?**
The server removes the chunked encoding, writes the body, then closes the pipe. The script receives EOF.

**Why must paths be cleaned before choosing the location?**
Otherwise the rules of one directory can be applied to a file in another one (see 6.1).

**Why not put the username in the cookie?**
The client can change a cookie, so it could pretend to be another user.
