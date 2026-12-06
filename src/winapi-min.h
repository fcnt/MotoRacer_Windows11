#define WINAPI __stdcall
#define IMPORT __declspec(dllimport)
typedef unsigned long DWORD;
typedef long LSTATUS;
typedef void *HKEY;
typedef const char *LPCSTR;
typedef unsigned char BYTE;
typedef DWORD REGSAM;
typedef HKEY *PHKEY;
typedef DWORD *LPDWORD;
typedef BYTE *LPBYTE;
#define NULL ((void *)0)
#define HKEY_LOCAL_MACHINE ((HKEY)0x80000002)
#define KEY_QUERY_VALUE 1
#define ERROR_SUCCESS 0
#define ERROR_FILE_NOT_FOUND 2
#define ERROR_INVALID_PARAMETER 87
#define ERROR_MORE_DATA 234
#define REG_SZ 1
#define REG_DWORD 4

IMPORT int WINAPI lstrcmpiA(LPCSTR, LPCSTR);
IMPORT char *WINAPI lstrcpynA(char *, LPCSTR, int);
IMPORT LSTATUS WINAPI RegOpenKeyExA(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
IMPORT LSTATUS WINAPI RegQueryValueExA(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
IMPORT LSTATUS WINAPI RegCloseKey(HKEY);
