#define WIN32_LEAN_AND_MEAN
#include "winapi-min.h"

static const char game_key[] = "SOFTWARE\\DelphineSoft\\MotoRacer\\CurrentVersion\\Moto";
static int local_key_token;
#define LOCAL_GAME_KEY ((HKEY)&local_key_token)

LSTATUS WINAPI OpenGameKey(HKEY key, LPCSTR subkey, DWORD options, REGSAM access, PHKEY result)
{
    if (key == HKEY_LOCAL_MACHINE && subkey && lstrcmpiA(subkey, game_key) == 0) {
        *result = LOCAL_GAME_KEY;
        return ERROR_SUCCESS;
    }
    return RegOpenKeyExA(key, subkey, options, access, result);
}

static DWORD game_product_id(void)
{
    HKEY key;
    char product_id[64] = "12345";
    char value[64];
    DWORD size = sizeof(value), type;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion",
                      0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        if (RegQueryValueExA(key, "ProductId", NULL, &type, (BYTE *)value, &size) == ERROR_SUCCESS &&
            type == REG_SZ && size && size < sizeof(value)) {
            value[size] = 0;
            lstrcpynA(product_id, value, sizeof(product_id));
        }
        RegCloseKey(key);
    }
    DWORD hash = 0;
    for (const signed char *p = (const signed char *)product_id; *p; ++p)
        hash = (hash << 1) ^ (DWORD)*p;
    return hash;
}

LSTATUS WINAPI QueryGameValue(HKEY key, LPCSTR name, LPDWORD reserved, LPDWORD type,
                              LPBYTE result, LPDWORD size)
{
    if (key != LOCAL_GAME_KEY)
        return RegQueryValueExA(key, name, reserved, type, result, size);

    const void *value;
    DWORD number, length, kind = REG_DWORD;
    if (!lstrcmpiA(name, "DataPath") || !lstrcmpiA(name, "SavingPath")) {
        value = ".\\";
        length = 3;
        kind = REG_SZ;
    } else if (!lstrcmpiA(name, "Language")) {
        value = "ENGLISH";
        length = 8;
        kind = REG_SZ;
    } else {
        if (!lstrcmpiA(name, "InstallType")) number = 3;
        else if (!lstrcmpiA(name, "Version")) number = 0;
        else if (!lstrcmpiA(name, "PId")) number = game_product_id();
        else return ERROR_FILE_NOT_FOUND;
        value = &number;
        length = sizeof(number);
    }

    if (type) *type = kind;
    if (!size) return ERROR_INVALID_PARAMETER;
    DWORD capacity = *size;
    *size = length;
    if (!result) return ERROR_SUCCESS;
    if (capacity < length) return ERROR_MORE_DATA;
    for (DWORD i = 0; i < length; ++i) result[i] = ((const BYTE *)value)[i];
    return ERROR_SUCCESS;
}

LSTATUS WINAPI CloseGameKey(HKEY key)
{
    return key == LOCAL_GAME_KEY ? ERROR_SUCCESS : RegCloseKey(key);
}

IMPORT LSTATUS WINAPI RegDeleteKeyA(HKEY, LPCSTR);
IMPORT LSTATUS WINAPI RegDeleteValueA(HKEY, LPCSTR);
IMPORT LSTATUS WINAPI RegSetValueExA(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD);
IMPORT LSTATUS WINAPI RegCreateKeyExA(HKEY, LPCSTR, DWORD, char *, DWORD, REGSAM, void *, PHKEY, LPDWORD);

LSTATUS WINAPI DeleteGameKey(HKEY key, LPCSTR name)
{
    return key == LOCAL_GAME_KEY ? 5 : RegDeleteKeyA(key, name);
}

LSTATUS WINAPI DeleteGameValue(HKEY key, LPCSTR name)
{
    return key == LOCAL_GAME_KEY ? 5 : RegDeleteValueA(key, name);
}

LSTATUS WINAPI SetGameValue(HKEY key, LPCSTR name, DWORD reserved, DWORD type, const BYTE *data, DWORD size)
{
    return key == LOCAL_GAME_KEY ? 5 : RegSetValueExA(key, name, reserved, type, data, size);
}

LSTATUS WINAPI CreateGameKey(HKEY key, LPCSTR name, DWORD reserved, char *class_name, DWORD options,
                            REGSAM access, void *attributes, PHKEY result, LPDWORD disposition)
{
    if (key == LOCAL_GAME_KEY) return 5;
    return RegCreateKeyExA(key, name, reserved, class_name, options, access, attributes, result, disposition);
}
