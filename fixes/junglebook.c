/* SPDX-License-Identifier: GPL-2.0-or-later */

/* (not so) gracefully handle DOS leftovers and disable MIDI file deletion, win9x vs NT difference */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static BYTE Bcd(WORD v)
{
	return (BYTE)(((v / 10) << 4) | (v % 10));
}

/* handle DOS leftovers the Win32 build still executes */
LONG WINAPI VehHandler(EXCEPTION_POINTERS *ep)
{
	CONTEXT *ctx = ep->ContextRecord;
	BYTE *ip = (BYTE *)ctx->Eip;

	switch(ep->ExceptionRecord->ExceptionCode)
	{
		case EXCEPTION_PRIV_INSTRUCTION:
			if(*ip == 0xFA || *ip == 0xFB)
			{
				DWORD old;
				if(VirtualProtect(ip, 1, PAGE_EXECUTE_READWRITE, &old))
				{
					*ip = 0x90;
					VirtualProtect(ip, 1, old, &old);
					FlushInstructionCache(GetCurrentProcess(), ip, 1);
				}
				ctx->Eip += 1;
				return EXCEPTION_CONTINUE_EXECUTION;
			}
			/* gameport: give up right away */
			if((ctx->Edx & 0xFFFF) == 0x201 && (*ip == 0xEC || *ip == 0xEE)) /* IN AL,DX / OUT DX,AL */
			{
				if(*ip == 0xEC)
				{
					ctx->Eax |= 0xFF;
					ctx->Ecx = (ctx->Ecx & 0xFFFF0000) | 1;
				}
				ctx->Eip += 1;
				return EXCEPTION_CONTINUE_EXECUTION;
			}
			break;

		case EXCEPTION_ACCESS_VIOLATION:
			/* BIOS read RTC time, seeds the RNG (0x402b14) */
			if(ip[0] == 0xCD && ip[1] == 0x1A && (ctx->Eax >> 8 & 0xFF) == 0x02)
			{
				SYSTEMTIME st;
				GetLocalTime(&st);
				ctx->Ecx = (ctx->Ecx & 0xFFFF0000) | Bcd(st.wHour) << 8 | Bcd(st.wMinute); /* CH:CL = hh:mm */
				ctx->Edx = (ctx->Edx & 0xFFFF0000) | Bcd(st.wSecond) << 8; /* DH = ss, DL = 0 (no DST) */
				ctx->EFlags &= ~1; /* CF clear: clock running */
				ctx->Eip += 2;
				return EXCEPTION_CONTINUE_EXECUTION;
			}
			break;
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

static void SkipMidiDelete(void)
{
	static const BYTE expect[] = { 0xE8, 0x9D, 0xC0, 0xFF, 0xFF };
	BYTE *p = (BYTE *)0x4063e0;
	DWORD old, i;

	for(i = 0; i < sizeof(expect); i++)
		if(p[i] != expect[i])
			return; /* different version? uh-oh. */
	if(VirtualProtect(p, sizeof(expect), PAGE_EXECUTE_READWRITE, &old))
	{
		for(i = 0; i < sizeof(expect); i++)
			p[i] = 0x90;
		VirtualProtect(p, sizeof(expect), old, &old);
		FlushInstructionCache(GetCurrentProcess(), p, sizeof(expect));
	}
}

BOOL WINAPI DllMainCRTStartup(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	static PVOID veh;

	switch(fdwReason)
	{
		case DLL_PROCESS_ATTACH:
		{
			veh = AddVectoredExceptionHandler(1, VehHandler);
			SkipMidiDelete();
			break;
		}

		case DLL_PROCESS_DETACH:
		{
			RemoveVectoredExceptionHandler(veh);
			break;
		}
	}
	return TRUE;
}
