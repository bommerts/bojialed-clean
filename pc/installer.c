#define COBJMACROS
#define CINTERFACE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <shlobj.h>
#include <objbase.h>
#include <shellapi.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define APP_NAME        L"BojiaLed PC"
#define APP_VERSION     L"1.0.0"
#define APP_PUBLISHER   L"BojiaLed Clean"
#define UNINST_REG_PATH L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\BojiaLedPC"
#define RES_ID_PAYLOAD  101

static const CLSID k_clsid_ShellLink =
    { 0x00021401, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID k_iid_IShellLinkW =
    { 0x000214F9, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const IID k_iid_IPersistFile =
    { 0x0000010B, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

static bool get_install_dir(wchar_t *out, size_t cap)
{
    wchar_t local_app[MAX_PATH];
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", local_app, MAX_PATH);
    if (len == 0 || len >= MAX_PATH - 40) {
        return false;
    }
    if (_snwprintf_s(out, cap, _TRUNCATE, L"%s\\Programs\\BojiaLedPC", local_app) < 0) {
        return false;
    }
    return true;
}

static bool get_shortcut_path(int csidl, wchar_t *out, size_t cap)
{
    wchar_t folder[MAX_PATH];
    if (FAILED(SHGetFolderPathW(NULL, csidl, NULL, 0, folder))) {
        return false;
    }
    return _snwprintf_s(out, cap, _TRUNCATE, L"%s\\BojiaLed PC.lnk", folder) >= 0;
}

static bool create_shortcut(const wchar_t *lnk_path, const wchar_t *target_exe, const wchar_t *work_dir)
{
    IShellLinkW *psl = NULL;
    IPersistFile *ppf = NULL;
    HRESULT hr = CoCreateInstance(&k_clsid_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                                  &k_iid_IShellLinkW, (void **)&psl);
    if (FAILED(hr) || !psl) {
        return false;
    }
    IShellLinkW_SetPath(psl, target_exe);
    IShellLinkW_SetWorkingDirectory(psl, work_dir);
    IShellLinkW_SetDescription(psl, L"BojiaLed PC Bluetooth LED Strip Controller");

    hr = IShellLinkW_QueryInterface(psl, &k_iid_IPersistFile, (void **)&ppf);
    if (SUCCEEDED(hr) && ppf) {
        hr = IPersistFile_Save(ppf, lnk_path, TRUE);
        IPersistFile_Release(ppf);
    }
    IShellLinkW_Release(psl);
    return SUCCEEDED(hr);
}

static bool extract_payload(const wchar_t *dest_path, DWORD *out_size)
{
    HRSRC hres = FindResourceW(NULL, MAKEINTRESOURCEW(RES_ID_PAYLOAD), RT_RCDATA);
    HGLOBAL hglob;
    const void *data;
    DWORD sz, written = 0;
    HANDLE hf;

    if (!hres) {
        return false;
    }
    sz = SizeofResource(NULL, hres);
    hglob = LoadResource(NULL, hres);
    if (!hglob || sz == 0) {
        return false;
    }
    data = LockResource(hglob);
    if (!data) {
        return false;
    }

    hf = CreateFileW(dest_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) {
        return false;
    }
    BOOL ok = WriteFile(hf, data, sz, &written, NULL);
    CloseHandle(hf);
    if (out_size) {
        *out_size = sz;
    }
    return ok && written == sz;
}

static void reg_set_str(HKEY hk, const wchar_t *name, const wchar_t *val)
{
    RegSetValueExW(hk, name, 0, REG_SZ, (const BYTE *)val,
                   (DWORD)((wcslen(val) + 1) * sizeof(wchar_t)));
}

static void reg_set_dword(HKEY hk, const wchar_t *name, DWORD val)
{
    RegSetValueExW(hk, name, 0, REG_DWORD, (const BYTE *)&val, sizeof(val));
}

static bool register_uninstaller(const wchar_t *install_dir, const wchar_t *exe_path,
                                 const wchar_t *uninst_exe, DWORD payload_bytes)
{
    HKEY hk = NULL;
    wchar_t uninst_cmd[MAX_PATH + 32];
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINST_REG_PATH, 0, NULL, 0,
                        KEY_WRITE, NULL, &hk, NULL) != ERROR_SUCCESS) {
        return false;
    }
    _snwprintf_s(uninst_cmd, MAX_PATH + 32, _TRUNCATE, L"\"%s\" --uninstall", uninst_exe);
    reg_set_str(hk, L"DisplayName", APP_NAME);
    reg_set_str(hk, L"DisplayVersion", APP_VERSION);
    reg_set_str(hk, L"Publisher", APP_PUBLISHER);
    reg_set_str(hk, L"InstallLocation", install_dir);
    reg_set_str(hk, L"DisplayIcon", exe_path);
    reg_set_str(hk, L"UninstallString", uninst_cmd);
    reg_set_dword(hk, L"EstimatedSize", (payload_bytes / 1024u) + 1u);
    reg_set_dword(hk, L"NoModify", 1u);
    reg_set_dword(hk, L"NoRepair", 1u);
    RegCloseKey(hk);
    return true;
}

static int do_uninstall(bool silent)
{
    wchar_t install_dir[MAX_PATH], exe_path[MAX_PATH], uninst_exe[MAX_PATH];
    wchar_t start_lnk[MAX_PATH], desk_lnk[MAX_PATH];

    if (!silent) {
        int r = MessageBoxW(NULL,
                            L"Uninstall BojiaLed PC 1.0.0 from this computer?",
                            L"BojiaLed PC Uninstall",
                            MB_YESNO | MB_ICONQUESTION);
        if (r != IDYES) {
            return 0;
        }
    }

    if (get_shortcut_path(CSIDL_PROGRAMS, start_lnk, MAX_PATH)) {
        DeleteFileW(start_lnk);
    }
    if (get_shortcut_path(CSIDL_DESKTOPDIRECTORY, desk_lnk, MAX_PATH)) {
        DeleteFileW(desk_lnk);
    }
    RegDeleteTreeW(HKEY_CURRENT_USER, UNINST_REG_PATH);

    if (get_install_dir(install_dir, MAX_PATH)) {
        _snwprintf_s(exe_path, MAX_PATH, _TRUNCATE, L"%s\\BojiaLedPC.exe", install_dir);
        _snwprintf_s(uninst_exe, MAX_PATH, _TRUNCATE, L"%s\\Uninstall.exe", install_dir);
        DeleteFileW(exe_path);
        /* Schedule self-removal after this process exits */
        MoveFileExW(uninst_exe, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
        RemoveDirectoryW(install_dir);
    }

    if (!silent) {
        MessageBoxW(NULL,
                    L"BojiaLed PC has been uninstalled.",
                    L"BojiaLed PC Uninstall",
                    MB_OK | MB_ICONINFORMATION);
    }
    return 0;
}

static int do_install(bool silent)
{
    wchar_t programs_root[MAX_PATH], install_dir[MAX_PATH];
    wchar_t exe_path[MAX_PATH], uninst_exe[MAX_PATH], self_path[MAX_PATH];
    wchar_t start_lnk[MAX_PATH], desk_lnk[MAX_PATH];
    DWORD payload_bytes = 0;
    bool make_desktop = true;
    bool launch_after = !silent;

    if (!get_install_dir(install_dir, MAX_PATH)) {
        if (!silent) {
            MessageBoxW(NULL, L"Could not resolve LOCALAPPDATA path.", L"BojiaLed PC Setup", MB_OK | MB_ICONERROR);
        }
        return 1;
    }

    if (!silent) {
        wchar_t prompt[512];
        int res;
        _snwprintf_s(prompt, 512, _TRUNCATE,
                     L"Install BojiaLed PC 1.0.0?\n\n"
                     L"Destination:\n%s\n\n"
                     L"This will create Start Menu and Desktop shortcuts and register an uninstaller in Windows Apps.",
                     install_dir);
        res = MessageBoxW(NULL, prompt, L"BojiaLed PC 1.0.0 Setup", MB_OKCANCEL | MB_ICONINFORMATION);
        if (res != IDOK) {
            return 0;
        }
    }

    /* Ensure parent %LOCALAPPDATA%\Programs exists */
    {
        wchar_t local_app[MAX_PATH];
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", local_app, MAX_PATH) > 0) {
            _snwprintf_s(programs_root, MAX_PATH, _TRUNCATE, L"%s\\Programs", local_app);
            CreateDirectoryW(programs_root, NULL);
        }
    }
    CreateDirectoryW(install_dir, NULL);

    _snwprintf_s(exe_path, MAX_PATH, _TRUNCATE, L"%s\\BojiaLedPC.exe", install_dir);
    _snwprintf_s(uninst_exe, MAX_PATH, _TRUNCATE, L"%s\\Uninstall.exe", install_dir);

    if (!extract_payload(exe_path, &payload_bytes)) {
        if (!silent) {
            MessageBoxW(NULL,
                        L"Failed to write BojiaLedPC.exe. Make sure BojiaLed PC is closed and try again.",
                        L"BojiaLed PC Setup",
                        MB_OK | MB_ICONERROR);
        }
        return 1;
    }

    if (GetModuleFileNameW(NULL, self_path, MAX_PATH) > 0) {
        CopyFileW(self_path, uninst_exe, FALSE);
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (get_shortcut_path(CSIDL_PROGRAMS, start_lnk, MAX_PATH)) {
        create_shortcut(start_lnk, exe_path, install_dir);
    }
    if (make_desktop && get_shortcut_path(CSIDL_DESKTOPDIRECTORY, desk_lnk, MAX_PATH)) {
        create_shortcut(desk_lnk, exe_path, install_dir);
    }
    CoUninitialize();

    register_uninstaller(install_dir, exe_path, uninst_exe, payload_bytes);

    if (!silent) {
        int launch = MessageBoxW(NULL,
                                 L"BojiaLed PC 1.0.0 has been installed.\n\nLaunch BojiaLed PC now?",
                                 L"BojiaLed PC 1.0.0 Setup",
                                 MB_YESNO | MB_ICONINFORMATION);
        launch_after = (launch == IDYES);
    }

    if (launch_after) {
        ShellExecuteW(NULL, L"open", exe_path, NULL, install_dir, SW_SHOWNORMAL);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR cmdLine, int nShow)
{
    bool uninstall = false;
    bool silent = false;
    (void)hInst;
    (void)hPrev;
    (void)nShow;

    if (cmdLine) {
        if (wcsstr(cmdLine, L"--uninstall") != NULL || wcsstr(cmdLine, L"/uninstall") != NULL) {
            uninstall = true;
        }
        if (wcsstr(cmdLine, L"--silent") != NULL || wcsstr(cmdLine, L"/S") != NULL) {
            silent = true;
        }
    }

    return uninstall ? do_uninstall(silent) : do_install(silent);
}
