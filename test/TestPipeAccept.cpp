// Standalone Win32 regression test. Build from the repository root:
// cl /EHsc /std:c++17 /IWeaselIPC test\TestPipeAccept.cpp
#include <windows.h>
#include <cstdio>
#include <string>
#include <thread>
#include <PipeAccept.h>

enum class Timing { Normal, Early, Disconnected };

static bool test_connection(Timing timing) {
  const auto name = std::wstring(LR"(\\.\pipe\WeaselAcceptTest-)") +
                    std::to_wstring(GetCurrentProcessId());
  HANDLE server = CreateNamedPipeW(
      name.c_str(), PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE,
      PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT, 1, 4096, 4096, 0,
      nullptr);
  if (server == INVALID_HANDLE_VALUE)
    return false;

  DWORD error = ERROR_SUCCESS;
  auto accept = [&] {
    try {
      weasel::AcceptPipe(server);
    } catch (DWORD code) {
      error = code;
    }
  };
  std::thread listener;
  if (timing == Timing::Normal) {
    listener = std::thread(accept);
    Sleep(10);
  }
  HANDLE client = CreateFileW(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                              nullptr, OPEN_EXISTING, 0, nullptr);
  if (client == INVALID_HANDLE_VALUE) {
    if (listener.joinable()) {
      CancelSynchronousIo(listener.native_handle());
      listener.join();
    } else {
      CloseHandle(server);
    }
    return false;
  }
  if (timing == Timing::Disconnected)
    CloseHandle(client);

  // In both early cases the client opened before ConnectNamedPipe.
  if (listener.joinable())
    listener.join();
  else
    accept();

  if (timing == Timing::Disconnected) {
    DWORD flags;
    bool closed = !GetHandleInformation(server, &flags) &&
                  GetLastError() == ERROR_INVALID_HANDLE;
    if (!closed)
      CloseHandle(server);
    printf("early disconnect: error=%lu, server closed=%d\n", error, closed);
    return error == ERROR_NO_DATA && closed;
  }

  DWORD value = 42, written = 0;
  if (!WriteFile(client, &value, sizeof(value), &written, nullptr)) {
    CloseHandle(client);
    CloseHandle(server);
    return false;
  }
  bool flushed = false;
  std::thread writer([&] { flushed = FlushFileBuffers(client) != FALSE; });
  DWORD received = 0, bytes = 0;
  if (error == ERROR_SUCCESS)
    ReadFile(server, &received, sizeof(received), &bytes, nullptr);
  const auto wait = WaitForSingleObject(writer.native_handle(), 500);
  CloseHandle(server);
  writer.join();
  CloseHandle(client);
  printf("%s connect: error=%lu, flush wait=%lu, received=%lu\n",
         timing == Timing::Normal ? "normal" : "early", error, wait, received);
  return wait == WAIT_OBJECT_0 && flushed && bytes == sizeof(value) &&
         received == value;
}

int main() {
  bool normal = test_connection(Timing::Normal);
  bool connected = test_connection(Timing::Early);
  bool disconnected = test_connection(Timing::Disconnected);
  return normal && connected && disconnected ? 0 : 1;
}
