#ifndef UNICODE
#define UNICODE
#endif

#include <windows.h>
#include <string>
#include <vector>
#include <winternl.h>
#include <cstdint>
#include <iostream>
#include "handle_wrapper.h"

typedef struct _LDR_DATA_TABLE_ENTRY64 {
    LIST_ENTRY InLoadOrderLinks;          // offset 0x0
    LIST_ENTRY InMemoryOrderLinks;        // offset 0x10
    LIST_ENTRY InInitializationOrderLinks;// offset 0x20
    PVOID DllBase;                        // offset 0x30
    PVOID EntryPoint;                      // offset 0x38
    ULONG SizeOfImage;                     // offset 0x40
    UNICODE_STRING FullDllName;            // offset 0x48
    UNICODE_STRING BaseDllName;            // offset 0x58
} LDR_DATA_TABLE_ENTRY64, *PLDR_DATA_TABLE_ENTRY64;

int main(int argc, char* argv[]) {
    unique_handle processHandle {
        OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, (DWORD)atoi(argv[1]))
    };

    if (!processHandle) {
        DWORD err = GetLastError();
        std::cerr << "OpenProcess failed: " << err;
        return 1;
    }

    PROCESS_BASIC_INFORMATION pbi;
    NTSTATUS ntstatus = NtQueryInformationProcess(
        processHandle.get(),
        ProcessBasicInformation,
        &pbi,
        sizeof(pbi),
        nullptr
    );

    if (!NT_SUCCESS(ntstatus)) {
        std::cerr << "NtQueryInformationProcess failed\n";
        return 1;
    }

    void* peb = pbi.PebBaseAddress;
    void* ldr = nullptr;
    SIZE_T bytesRead;
    BOOL ok = ReadProcessMemory(
        processHandle.get(),
        (char*)peb + 0x018,
        &ldr,
        sizeof(ldr),
        &bytesRead
    );

    if (!ok || bytesRead != sizeof(ldr)) {
        DWORD err = GetLastError();
        std::cerr << "ReadProcessMemory failed: " << err;
        return 1;
    }

    LIST_ENTRY entry {};
    ok = ReadProcessMemory(
        processHandle.get(),
        (char*)ldr + 0x010,
        &entry,
        sizeof(LIST_ENTRY),
        nullptr
    );

    if (!ok) {
        DWORD err = GetLastError();
        std::cerr << "ReadProcessMemory LIST_ENTRY failed: " << err;
        return 1;
    }

    PLIST_ENTRY headAddr = (PLIST_ENTRY)((char*)ldr + 0x10);
    PLIST_ENTRY current = entry.Flink;
    if (current == headAddr) {
        std::cerr << "Empty LIST_ENTRY\n";
        return 1;
    }

    std::vector<std::wstring> dllNameList {};
    while (current != headAddr) {
        LDR_DATA_TABLE_ENTRY64 tableEntry {};
        ReadProcessMemory(processHandle.get(), (char*)current, &tableEntry, sizeof(LDR_DATA_TABLE_ENTRY64), nullptr);
        UNICODE_STRING fullDllName = tableEntry.FullDllName;
        if (fullDllName.Buffer && fullDllName.Length) {
            std::vector<wchar_t> buffer (fullDllName.Length / sizeof(wchar_t));
            ReadProcessMemory(processHandle.get(), fullDllName.Buffer, buffer.data(), buffer.size() * sizeof(wchar_t), nullptr);
            std::wstring dllName;
            dllName.assign(buffer.begin(), buffer.end());
            dllNameList.push_back(dllName);
        }
        current = tableEntry.InLoadOrderLinks.Flink;
    }

    for (auto const& name : dllNameList) {
        std::wcout << name << "\n";
    }
    return 0;
}
