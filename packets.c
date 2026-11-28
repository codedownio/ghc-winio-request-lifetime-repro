#include <windows.h>
#include <stdio.h>
static HANDLE port;
static int packets(void) {
  int n = 0; DWORD b; ULONG_PTR k; OVERLAPPED *o;
  while (GetQueuedCompletionStatus(port, &b, &k, &o, 50) || o) n++;
  return n;
}
static void run(const char *name, DWORD mode, UCHAR skip, int bufsz) {
  char pname[64]; static int i; sprintf(pname, "\\\\.\\pipe\\pk%d_%lu", i++, GetCurrentProcessId());
  HANDLE srv = CreateNamedPipeA(pname, PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED, mode|(mode?PIPE_READMODE_MESSAGE:0), 1, 4096, 4096, 0, NULL);
  HANDLE cli = CreateFileA(pname, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
  CreateIoCompletionPort(srv, port, 1, 0);
  if (skip) SetFileCompletionNotificationModes(srv, skip);
  DWORD w; WriteFile(cli, "hello world", 11, &w, NULL);
  Sleep(20);
  OVERLAPPED ov = {0}; char buf[64]; DWORD got = 0;
  BOOL ok = ReadFile(srv, buf, bufsz, &got, &ov);
  DWORD err = ok ? 0 : GetLastError();
  printf("%-34s ReadFile=%d err=%-4lu packets=%d\n", name, ok, err, packets());
  CloseHandle(cli); CloseHandle(srv);
}
int main(void) {
  port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
  run("byte pipe, data ready, no skip", 0, 0, 64);
  run("byte pipe, data ready, skip", 0, FILE_SKIP_COMPLETION_PORT_ON_SUCCESS, 64);
  run("msg pipe, partial read, no skip", PIPE_TYPE_MESSAGE, 0, 4);
  run("msg pipe, partial read, skip", PIPE_TYPE_MESSAGE, FILE_SKIP_COMPLETION_PORT_ON_SUCCESS, 4);
  return 0;
}
