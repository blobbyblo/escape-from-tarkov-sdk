#pragma once

#include "Utils.h"
#include "Classes.h"
#include "Helpers.h"

namespace SDK {
	inline uintptr_t UnityBaseAddress = 0x0;

	inline uintptr_t GameObjectManagerAddress = 0x0;
	inline uintptr_t AllCamerasManagerAddress  = 0x0;

	inline auto Initialize() -> bool {
		SDK::UnityBaseAddress = Utils::GetModuleByName(x(L"UnityPlayer.dll"));
		if (!Memory::QueryValid(SDK::UnityBaseAddress)) {
			MessageBoxA(0, x("Please send this error code to the developers.\nError Code: 0x0001"), x("Fatal Error"), MB_ICONERROR);
			return false;
		}

		SDK::GameObjectManagerAddress = *(uintptr_t*)(SDK::UnityBaseAddress + 0x17FFD28);
		if (!Memory::QueryValid(SDK::GameObjectManagerAddress)) {
			MessageBoxA(0, x("Please send this error code to the developers.\nError Code: 0x0002"), x("Fatal Error"), MB_ICONERROR);
			return false;
		}

		SDK::AllCamerasManagerAddress = *(uintptr_t*)(SDK::UnityBaseAddress + 0x179F500);
		if (!Memory::QueryValid(SDK::AllCamerasManagerAddress)) {
			MessageBoxA(0, x("Please send this error code to the developers.\nError Code: 0x0003"), x("Fatal Error"), MB_ICONERROR);
			return false;
		}

		mono::MonoBaseAddress = (uintptr_t)Utils::GetMonoByExport();
		if (!Memory::QueryValid(mono::MonoBaseAddress)) {
			MessageBoxA(0, x("Please send this error code to the developers.\nError Code: 0x0004"), x("Fatal Error"), MB_ICONERROR);
			return false;
		}

		return true;
	}
}
