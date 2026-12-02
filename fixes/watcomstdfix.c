/* SPDX-License-Identifier: GPL-2.0-or-later */

/* initialize std handles for old Watcom C runtime */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

BOOL WINAPI DllMainCRTStartup(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	if(fdwReason == DLL_PROCESS_ATTACH)
	{
		if(!GetStdHandle(STD_INPUT_HANDLE))
			SetStdHandle(STD_INPUT_HANDLE, INVALID_HANDLE_VALUE);
		if(!GetStdHandle(STD_OUTPUT_HANDLE))
			SetStdHandle(STD_OUTPUT_HANDLE, INVALID_HANDLE_VALUE);
		if(!GetStdHandle(STD_ERROR_HANDLE))
			SetStdHandle(STD_ERROR_HANDLE, INVALID_HANDLE_VALUE);
	}
	return TRUE;
}
