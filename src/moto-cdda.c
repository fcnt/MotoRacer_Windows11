#include "winapi-min.h"

typedef DWORD (WINAPI *MciCommand)(DWORD, unsigned int, DWORD, void *);
IMPORT void *WINAPI GetModuleHandleA(LPCSTR);
IMPORT void *WINAPI LoadLibraryExA(LPCSTR, void *, DWORD);
IMPORT void *WINAPI GetProcAddress(void *, LPCSTR);
typedef unsigned short WCHAR;
IMPORT DWORD WINAPI GetModuleFileNameW(void *, WCHAR *, DWORD);
IMPORT void *WINAPI CreateFileW(const WCHAR *, DWORD, DWORD, void *, DWORD, DWORD, void *);
IMPORT int WINAPI ReadFile(void *, void *, DWORD, LPDWORD, void *);
IMPORT DWORD WINAPI GetFileSize(void *, LPDWORD);
IMPORT int WINAPI CloseHandle(void *);

enum {
    MCI_STATUS = 0x0814,
    MCI_TRACK = 0x0010,
    MCI_STATUS_ITEM = 0x0100,
    MCI_STATUS_LENGTH = 1,
    MCI_STATUS_TIME_FORMAT = 6,
    MCI_FORMAT_MSF = 2,
    MCIERR_INTERNAL = 277
};

struct MciStatus {
    DWORD callback;
    DWORD value;
    DWORD item;
    DWORD track;
};

static DWORD cdda_length_msf(DWORD track)
{
    WCHAR path[260];
    static const WCHAR name[] = L"Music\\Track00.wav";
    DWORD end = GetModuleFileNameW(NULL, path, sizeof(path) / sizeof(path[0]));
    if (!end || end >= sizeof(path) / sizeof(path[0])) return 0;
    while (end && path[end - 1] != '\\') --end;
    if (end + sizeof(name) / sizeof(name[0]) > sizeof(path) / sizeof(path[0])) return 0;
    for (DWORD i = 0; i < sizeof(name) / sizeof(name[0]); ++i) path[end + i] = name[i];
    path[end + 11] = (WCHAR)('0' + track / 10);
    path[end + 12] = (WCHAR)('0' + track % 10);
    void *file = CreateFileW(path, 0x80000000u, 1, NULL, 3, 0x80, NULL);
    if (file == (void *)-1) return 0;

    DWORD wav[11], read;
    int ok = ReadFile(file, wav, sizeof(wav), &read, NULL);
    DWORD file_size = GetFileSize(file, NULL);
    CloseHandle(file);
    if (!ok || read != sizeof(wav) || wav[0] != 0x46464952 || wav[2] != 0x45564157 ||
        wav[3] != 0x20746d66 || wav[4] != 16 || wav[5] != 0x00020001 ||
        wav[6] != 44100 || wav[7] != 176400 || wav[8] != 0x00100004 ||
        wav[9] != 0x61746164 || file_size < sizeof(wav) || wav[10] != file_size - sizeof(wav) ||
        wav[10] % 2352 != 0)
        return 0;

    DWORD frames = wav[10] / 2352;
    DWORD minutes = frames / (75 * 60);
    if (minutes > 255) return 0;
    return minutes | (((frames / 75) % 60) << 8) | ((frames % 75) << 16);
}

DWORD WINAPI SendCddaCommand(DWORD device, unsigned int command, DWORD flags, void *parameters)
{
    void *module = GetModuleHandleA("_mrcda.dll");
    if (!module) module = LoadLibraryExA("_mrcda.dll", NULL, 0x200);
    MciCommand send = module ? (MciCommand)GetProcAddress(module, "mciSendCommandA") : NULL;
    if (!send) return MCIERR_INTERNAL;

    DWORD result = send(device, command, flags, parameters);
    if (result || !parameters || command != MCI_STATUS ||
        (flags & (MCI_STATUS_ITEM | MCI_TRACK)) != (MCI_STATUS_ITEM | MCI_TRACK))
        return result;

    struct MciStatus *status = parameters;
    if (status->item != MCI_STATUS_LENGTH || status->track < 2 || status->track > 13)
        return result;

    struct MciStatus format = {0, 0, MCI_STATUS_TIME_FORMAT, 0};
    if (!send(device, MCI_STATUS, MCI_STATUS_ITEM, &format) && format.value == MCI_FORMAT_MSF) {
        DWORD exact_length = cdda_length_msf(status->track);
        if (exact_length) status->value = exact_length;
    }
    return result;
}
