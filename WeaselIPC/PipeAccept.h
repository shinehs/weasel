#pragma once
#include <windows.h>

namespace weasel {

// Takes ownership on failure: the caller cannot finalize a handle that was
// never returned by _ConnectServerPipe.
inline void AcceptPipe(HANDLE pipe) {
  if (pipe == INVALID_HANDLE_VALUE)
    throw ::GetLastError();
  if (::ConnectNamedPipe(pipe, nullptr))
    return;

  const DWORD error = ::GetLastError();
  // A client can connect between CreateNamedPipe and ConnectNamedPipe.
  if (error == ERROR_PIPE_CONNECTED)
    return;

  ::CloseHandle(pipe);
  throw error;
}

}  // namespace weasel
