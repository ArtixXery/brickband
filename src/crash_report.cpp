// lrb - crash reports (crash_report.h). The text says where it was: the module and the offset in it, for each caller.

#include "crash_report.h"

#include "../res/version.h"

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cwchar>
#include <exception>

namespace {

using WriteDumpFunction = BOOL(WINAPI*)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE, PMINIDUMP_EXCEPTION_INFORMATION,
                                        PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);
WriteDumpFunction g_write_dump = nullptr;  // loaded at the start: not in a crashed process
wchar_t g_logs[1024] = {};
LPTOP_LEVEL_EXCEPTION_FILTER g_previous = nullptr;

void PrintPlace(FILE* out, const void* address) {
  HMODULE module = nullptr;
  wchar_t path[1024] = L"?";
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         static_cast<const wchar_t*>(address), &module)) {
    GetModuleFileNameW(module, path, DWORD(std::size(path)));
  }
  const wchar_t* name = std::wcsrchr(path, L'\\');
  std::fprintf(out, "  %ls + 0x%llX\n", name ? name + 1 : path,
               static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(module)));
}

void Report(const char* what, EXCEPTION_POINTERS* exception) {
  static std::atomic<bool> done{false};
  if (done.exchange(true) || !g_logs[0]) return;
  SYSTEMTIME t;
  GetLocalTime(&t);
  wchar_t path[1200];
  std::swprintf(path, std::size(path), L"%ls\\crash_%04u%02u%02u_%02u%02u%02u.txt", g_logs, t.wYear, t.wMonth, t.wDay, t.wHour,
                t.wMinute, t.wSecond);
  if (FILE* out = _wfopen(path, L"w")) {
    std::fprintf(out, "Brick Band " RECOMP_VERSION_STR ": %s", what);
    if (exception) {
      const EXCEPTION_RECORD& record = *exception->ExceptionRecord;
      std::fprintf(out, " 0x%08lX", record.ExceptionCode);
      if (record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters >= 2) {
        std::fprintf(out, " (%s 0x%llX)", record.ExceptionInformation[0] == 1 ? "writing" : "reading",
                     static_cast<unsigned long long>(record.ExceptionInformation[1]));
      }
    }
    std::fprintf(out, ", thread %lu\n", GetCurrentThreadId());
    if (exception) {
      // The callers, from the crashed place: unwound with the system's tables.
      CONTEXT context = *exception->ContextRecord;
      for (int depth = 0; depth < 40 && context.Rip; ++depth) {
        PrintPlace(out, reinterpret_cast<const void*>(context.Rip));
        std::fflush(out);
        DWORD64 image = 0, frame = 0;
        void* handler = nullptr;
        if (PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &image, nullptr)) {
          RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, context.Rip, function, &context, &handler, &frame, nullptr);
        } else {
          MEMORY_BASIC_INFORMATION memory;
          if (!VirtualQuery(reinterpret_cast<void*>(context.Rsp), &memory, sizeof(memory)) || memory.State != MEM_COMMIT) break;
          context.Rip = *reinterpret_cast<DWORD64*>(context.Rsp);
          context.Rsp += 8;
        }
      }
    }
    std::fclose(out);
  }
  if (!g_write_dump) return;
  std::wcscpy(std::wcsrchr(path, L'.'), L".dmp");
  HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return;
  MINIDUMP_EXCEPTION_INFORMATION information = {GetCurrentThreadId(), exception, FALSE};
  g_write_dump(GetCurrentProcess(), GetCurrentProcessId(), file, MINIDUMP_TYPE(MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules),
               exception ? &information : nullptr, nullptr, nullptr);
  CloseHandle(file);
}

LONG WINAPI OnCrash(EXCEPTION_POINTERS* exception) {
  Report("it stopped with the exception", exception);
  return g_previous ? g_previous(exception) : EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace

namespace lrb {

void InstallCrashReport(const std::filesystem::path& logs) {
  std::wcsncpy(g_logs, logs.c_str(), std::size(g_logs) - 1);
  if (HMODULE library = LoadLibraryW(L"dbghelp.dll")) {
    g_write_dump = reinterpret_cast<WriteDumpFunction>(GetProcAddress(library, "MiniDumpWriteDump"));
  }
  g_previous = SetUnhandledExceptionFilter(OnCrash);
  std::signal(SIGABRT, [](int) { Report("it stopped itself (abort)", nullptr); });
}

}  // namespace lrb

#else

namespace lrb {
void InstallCrashReport(const std::filesystem::path&) {}
}  // namespace lrb

#endif
