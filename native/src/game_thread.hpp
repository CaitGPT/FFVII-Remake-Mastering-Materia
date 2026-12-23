// Mastering Materia (Remake): is this the game thread?
//
// Unreal Engine 4.18 runs its game thread on the process's main thread (the one that started the process; the engine
// records it as GGameThreadId at start-up). The mod finds that thread once, as the process's oldest thread, and adds
// copies only from a ProcessEvent callback on it. No game code is needed for this, so nothing can go stale between
// builds. (The Rebirth mod read the async loader's thread slot instead; Remake's 4.18 loader differs.)
#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>

namespace MasteringMateria::GameThread
{
    inline DWORD id = 0;
    inline std::string how = "not checked";

    // Once, while the mod starts.
    inline void Find()
    {
        const DWORD pid = GetCurrentProcessId();
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) { how = "no thread list; no copies are added"; return; }
        THREADENTRY32 te{};
        te.dwSize = sizeof(te);
        ULONGLONG oldest = ~0ull;
        for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
            if (te.th32OwnerProcessID != pid) continue;
            HANDLE t = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
            if (!t) continue;
            FILETIME created{}, exited{}, kernel{}, user{};
            if (GetThreadTimes(t, &created, &exited, &kernel, &user)) {
                const ULONGLONG c = (ULONGLONG(created.dwHighDateTime) << 32) | created.dwLowDateTime;
                if (c < oldest) { oldest = c; id = te.th32ThreadID; }
            }
            CloseHandle(t);
        }
        CloseHandle(snap);
        how = id ? "main thread " + std::to_string(id) : "main thread not found; no copies are added";
    }
    inline bool On() { return id != 0 && GetCurrentThreadId() == id; }
}
