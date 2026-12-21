#include <windows.h>
#include <PipeChannel.h>
#include <cstdio>
#include <thread>
#include <string>

int main() {
  const auto name = std::wstring(LR"(\\.\pipe\WeaselTimeoutTest-)") +
                    std::to_wstring(GetCurrentProcessId());
  weasel::PipeChannel<DWORD> client{std::wstring(name)};
  DWORD request = 77;
  for (int i = 0; i < 4; ++i) {
    HANDLE s = CreateNamedPipeW(name.c_str(), PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT, 1, 65536,
        65536, 0, nullptr);
    if (s == INVALID_HANDLE_VALUE || !client.Connect())
      return 2;
    if (!ConnectNamedPipe(s, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED)
      return 3;
    std::thread server([&] {
      DWORD req = 0, n = 0;
      if (i == 0) {
        Sleep(1600);  // Connected, no reader.
      } else if (ReadFile(s, &req, sizeof(req), &n, nullptr) && req == request) {
        if (i == 1) {
          Sleep(1600);  // Read, no response.
        } else if (i == 2) {
          struct Reply { DWORD result; wchar_t text[4]; } reply{88, L"yes"};
          WriteFile(s, &reply, sizeof(reply), &n, nullptr);
          FlushFileBuffers(s);
        } else {
          DWORD reply = 99;
          WriteFile(s, &reply, sizeof(reply), &n, nullptr);
          FlushFileBuffers(s);
        }
      }
      CloseHandle(s);
    });
    DWORD error = 0, result = 0;
    auto start = GetTickCount64();
    try {
      result = client.Transact(request);
    } catch (DWORD e) {
      error = e;
    }
    auto ms = GetTickCount64() - start;
    server.join();
    std::wstring body;
    std::function<bool(LPWSTR, UINT)> take = [&](LPWSTR buf, UINT) {
      body = buf;
      return true;
    };
    if (i >= 2) client.HandleResponseData(take);
    printf("case=%d elapsed=%llu ms error=%lu connected=%d result=%lu\n",
           i, ms, error, client.Connected(), result);
    if (i < 2 && (ms > 1200 || error != ERROR_TIMEOUT || client.Connected()))
      return 4;
    if (i == 2 && (result != 88 || body != L"yes")) return 5;
    if (i == 3 && (result != 99 || !body.empty())) return 6;
    client.Disconnect();
  }
  return 0;
}
