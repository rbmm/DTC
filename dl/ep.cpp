#include "stdafx.h"

_NT_BEGIN

void ExecSelf(PWSTR lpCommandLine)
{
	_LDR_DATA_TABLE_ENTRY* ldte;
	if (0 <= LdrFindEntryForAddress(&__ImageBase, &ldte))
	{
		PWSTR lpApplicationName = ldte->FullDllName.Buffer;
		ULONG Length = ldte->FullDllName.Length;
		if (ldte->FullDllName.MaximumLength < Length + sizeof(WCHAR) ||
			*(WCHAR*)RtlOffsetToPointer(lpApplicationName, Length))
		{
			PWSTR psz = (PWSTR)alloca(Length + sizeof(WCHAR));
			lpApplicationName = (PWSTR)memcpy(psz, lpApplicationName, Length);
			*(WCHAR*)RtlOffsetToPointer(lpApplicationName, Length) = 0;
		}

		STARTUPINFOW si = { sizeof(si) };
		PROCESS_INFORMATION pi;
		if (CreateProcessW(lpApplicationName, lpCommandLine, 0, 0, 0, 0, 0, 0, &si, &pi))
		{
			NtClose(pi.hThread);
			NtClose(pi.hProcess);
		}
	}
}

void ExecSelf(PCWSTR fmt, HWND hwndParent, HWND hwnd = 0)
{
	PWSTR lpCommandLine = 0;
	int len = 0;

	while (0 < (len = _snwprintf(lpCommandLine, len, fmt, hwndParent, hwnd)))
	{
		if (lpCommandLine)
		{
			ExecSelf(lpCommandLine);
			break;
		}

		lpCommandLine = (PWSTR)alloca(++len * sizeof(WCHAR));
	}
}

bool dotask()
{
	if (PWSTR psz = wcschr(GetCommandLineW(), '\n'))
	{
		if (HWND hwndParent = (HWND)_wcstoui64(psz + 1, &psz, 16))
		{
			switch (*psz)
			{
			case 0:
				if (AllocConsole())
				{
					if (HWND hwnd = GetConsoleWindow())
					{
						SetConsoleTitle(L"child");
						ExecSelf(L"\n%p\n%p", hwndParent, hwnd);
						return true;
					}
				}
				break;
			case '\n':
				if (HWND hwnd = (HWND)_wcstoui64(psz + 1, &psz, 16))
				{
					if (!*psz)
					{
						RECT rc;
						POINT pt{};
						if (!GetClientRect(hwndParent, &rc) ||
							!ClientToScreen(hwndParent, &pt) ||
							!MoveWindow(hwnd, pt.x, pt.y, rc.right, rc.bottom, TRUE))
						{
							GetLastError();
						}
					}
				}
				break;
			}
		}
	}
	else
	{
		if (AllocConsole())
		{
			if (HWND hwnd = GetConsoleWindow())
			{
				SetConsoleTitle(L"Parent");
				ExecSelf(L"\n%p\n%p" + _countof("\n%p") - 1, hwnd);
				return true;
			}
		}
	}

	return false;
}

void WINAPI ep(void*)
{
	if (dotask())
	{
		if (HMODULE hmod = LoadLibraryW(L"msvcrt"))
		{
			union {
				int (__cdecl * _getch)();
				PVOID pv;
			};
			if (pv = GetProcAddress(hmod, "_getch"))
			{
				_getch();
			}
		}
	}
	ExitProcess(0);
}

_NT_END