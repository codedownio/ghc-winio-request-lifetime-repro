# WinIO: a request can return while its completion packet is still due

GHC's native I/O manager (`--io-manager=native`) frees a request's `HASKELL_OVERLAPPED` when
`withOverlappedEx` returns. Windows queues a completion packet for every request on a handle
associated with a completion port, except a request that fails immediately, or one that succeeds
immediately on a handle with `FILE_SKIP_COMPLETION_PORT_ON_SUCCESS`
([`SetFileCompletionNotificationModes`](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-setfilecompletionnotificationmodes)).
GHC sets that flag only on regular files it opens itself, so a read from a pipe, such as a child's
output from `createProcess`, that finds data waiting succeeds immediately, is completed inline, and
still queues a packet. When the I/O manager dequeues it, it reads the freed memory.

This program shows the Windows side: it reads from a named pipe associated with a completion port,
with and without the flag, and counts the packets that arrive.

## Running it

On Windows, with GHC's bundled C toolchain:

```
ghc packets.c -no-hs-main -o packets.exe
packets.exe
```

Output (Windows 11, 10.0.26100):

```
byte pipe, data ready, no skip     ReadFile=1 err=0    packets=1
byte pipe, data ready, skip        ReadFile=1 err=0    packets=0
msg pipe, partial read, no skip    ReadFile=0 err=997  packets=1
msg pipe, partial read, skip       ReadFile=0 err=997  packets=1
```

`ReadFile=1` is an immediate success. Without the flag it still queues a packet; with it, none. A
request that goes pending (`err=997`, `ERROR_IO_PENDING`) queues one either way.

## The fix we carry

[`request-lifetime.patch`](request-lifetime.patch) keeps each request in one `malloc`'d block
until the request has returned and any packet due for it has been dequeued. It's against GHC
9.14.1 with our other WinIO patches applied, among them the backport of
[!16838](https://gitlab.haskell.org/ghc/ghc/-/merge_requests/16838) and a change to the cancel
path, so it doesn't apply cleanly on plain 9.14.1.
