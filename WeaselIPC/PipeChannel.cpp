#include "stdafx.h"
#include "PipeAccept.h"

#include <PipeChannel.h>

using namespace weasel;
using namespace std;
using namespace boost;

#define _ThrowLastError throw ::GetLastError()
#define _ThrowCode(__c) throw __c
#define _ThrowIfNot(__c)                 \
  {                                      \
    DWORD err;                           \
    if ((err = ::GetLastError()) != __c) \
      throw err;                         \
  }

PipeChannelBase::PipeChannelBase(std::wstring&& pn_cmd,
                                 size_t bs = 4 * 1024,
                                 SECURITY_ATTRIBUTES* s = NULL)
    : pname(pn_cmd), buff_size(bs), sa(s) {};

PipeChannelBase::~PipeChannelBase() {
  // Thread-specific pointers are cleaned up automatically
}

bool PipeChannelBase::_Ensure() {
  try {
    HANDLE* phandle = _GetPipeHandle();
    if (_Invalid(*phandle)) {
      *phandle = _Connect(pname.c_str());
      return !_Invalid(*phandle);
    }
  } catch (...) {
    return false;
  }

  return true;
}

HANDLE PipeChannelBase::_Connect(const wchar_t* name) {
  HANDLE pipe = _TryConnect();
  if (_Invalid(pipe)) {
    if (!::WaitNamedPipe(name, 150))
      _ThrowLastError;
    pipe = _TryConnect();
    if (_Invalid(pipe))
      throw DWORD(ERROR_PIPE_BUSY);
  }
  DWORD mode = PIPE_READMODE_MESSAGE;
  if (!SetNamedPipeHandleState(pipe, &mode, NULL, NULL)) {
    const DWORD error = GetLastError();
    CloseHandle(pipe);
    throw error;
  }
  return pipe;
}

// The caller runs on an application's UI thread. A stalled server must not
// hold it in FlushFileBuffers or a synchronous read. Never replay a key on
// timeout: the server may already have processed it.
DWORD PipeChannelBase::_Exchange(HANDLE pipe, DWORD size) {
  auto ctx = _GetContext();
  if (!ctx->reply)
    ctx->reply = std::make_unique<char[]>(buff_size + sizeof(wchar_t));
  OVERLAPPED op{};
  op.hEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
  if (!op.hEvent)
    _ThrowLastError;
  DWORD received = 0;
  DWORD error = ERROR_SUCCESS;
  if (!TransactNamedPipe(pipe, ctx->buffer.get(), size, ctx->reply.get(),
                         static_cast<DWORD>(buff_size), &received, &op)) {
    error = GetLastError();
    if (error == ERROR_IO_PENDING) {
      if (GetOverlappedResultEx(pipe, &op, &received, 500, FALSE)) {
        error = ERROR_SUCCESS;
      } else {
        error = GetLastError();
        if (error == WAIT_TIMEOUT) {
          CancelIoEx(pipe, &op);
          // The OVERLAPPED and both buffers must live until cancellation completes.
          GetOverlappedResult(pipe, &op, &received, TRUE);
          error = ERROR_TIMEOUT;
        }
      }
    }
  }
  CloseHandle(op.hEvent);
  if (error != ERROR_SUCCESS)
    throw error;
  memset(ctx->reply.get() + received, 0, sizeof(wchar_t));
  return received;
}

HANDLE PipeChannelBase::_TryConnect() {
  auto pipe = ::CreateFile(pname.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
  if (!_Invalid(pipe)) {
    // connected to the pipe
    return pipe;
  }
  // being busy is not really an error since we just need to wait.
  _ThrowIfNot(ERROR_PIPE_BUSY);
  // All pipe instances are busy
  return INVALID_HANDLE_VALUE;
}

size_t PipeChannelBase::_WritePipe(HANDLE pipe, size_t s, char* b) {
  DWORD lwritten;
  if (!::WriteFile(pipe, b, s, &lwritten, NULL) || lwritten <= 0) {
    _ThrowLastError;
  }
  ::FlushFileBuffers(pipe);
  return lwritten;
}

void PipeChannelBase::_FinalizePipe(HANDLE& p) {
  if (!_Invalid(p)) {
    DisconnectNamedPipe(p);
    CloseHandle(p);
  }
  p = INVALID_HANDLE_VALUE;
}

void PipeChannelBase::_Receive(HANDLE pipe, LPVOID msg, size_t rec_len) {
  DWORD lread;
  BOOL success = ::ReadFile(pipe, msg, rec_len, &lread, NULL);
  if (!success) {
    _ThrowIfNot(ERROR_MORE_DATA);

    auto ctx = _GetContext();
    memset(ctx->buffer.get(), 0, buff_size);
    success = ::ReadFile(pipe, ctx->buffer.get(), buff_size, &lread, NULL);
    if (!success) {
      _ThrowLastError;
    }
  }
  _GetContext()->has_body = false;
}

HANDLE PipeChannelBase::_ConnectServerPipe(std::wstring& pn) {
  HANDLE pipe =
      CreateNamedPipe(pn.c_str(), PIPE_ACCESS_DUPLEX,
                      PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
                      PIPE_UNLIMITED_INSTANCES, buff_size, buff_size, 0, sa);
  AcceptPipe(pipe);
  return pipe;
}
