// "The Object.exe" in the folder of the game: starts the program that lies deeper in the folders.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

static int Say(const wchar_t* text)
{
	MessageBoxW(nullptr, text, L"The Object", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
	return 1;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int)
{
	static wchar_t self[32768];
	GetModuleFileNameW(nullptr, self, 32768);
	std::wstring dir(self);
	dir.erase(dir.find_last_of(L"\\/") + 1);
	const std::wstring exe = dir + L"TheObject\\Binaries\\Win64\\TheObject-Win64-Shipping.exe";
	if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES)
		return Say(L"Сначала распакуйте архив целиком, потом запускайте игру из распакованной папки.\n\nUnpack the whole archive first, then start the game from the unpacked folder.");
	std::wstring cmd = L"\"" + exe + L"\" " + args;
	STARTUPINFOW si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi;
	if (!CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, dir.c_str(), &si, &pi))
		return Say(L"Игра не запустилась. Возможно, её остановил антивирус: добавьте папку игры в исключения.\n\nThe game did not start. An antivirus program may have stopped it: add the folder of the game to its exceptions.");
	AllowSetForegroundWindow(pi.dwProcessId);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return 0;
}
