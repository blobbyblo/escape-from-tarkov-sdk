#pragma once

#include <cstdint>
#include <Windows.h>

#define NtCurrentProcess() ( (HANDLE)(LONG_PTR) -1 )
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)

namespace Memory {
    inline bool QueryValid(uint64_t ptr, size_t size = 0x8) {
        MEMORY_BASIC_INFORMATION mbi;

        auto vq_size = VirtualQuery(
            (PVOID)ptr,
            &mbi,
            sizeof(MEMORY_BASIC_INFORMATION)
        );

        if (vq_size < size)
            return false;

        if (mbi.State != MEM_COMMIT)
            return false;

        if (mbi.Protect == PAGE_NOACCESS || mbi.Protect == PAGE_EXECUTE)
            return false;

        size_t block      = (size_t)((char*)ptr - (char*)mbi.AllocationBase);
        size_t block_size = mbi.RegionSize - block;

        if (block_size < size)
            return QueryValid(ptr + block_size, size - block_size);

        return true;
    }

    template <size_t idx, typename return_type, typename... arg>
    __forceinline return_type CallVirtualFunction(void* instance, arg... args)
    {
        using fn = return_type(__thiscall*)(void*, arg...);

        auto function = (*reinterpret_cast<fn**>(instance))[idx];
        return function(instance, args...);
    }
}
