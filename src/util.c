#include "util.h"

wchar_t *widen(const char *str) {
    const int reqsz = MultiByteToWideChar(CP_UTF8, 0, str, -1, NULL, 0);
    wchar_t *result = malloc(reqsz * sizeof(wchar_t));

    MultiByteToWideChar(CP_UTF8, 0, str, -1, result, reqsz);
    return result;
}

char *narrow(const wchar_t *str) {
    const int reqsz = WideCharToMultiByte(CP_UTF8, 0, str, -1, NULL, 0, NULL, NULL);
    char *result = malloc(reqsz * sizeof(char));

    WideCharToMultiByte(CP_UTF8, 0, str, -1, result, reqsz, NULL, NULL);
    return result;
}

char *ws2s(const wchar_t *wstr) {
    if (wstr == NULL) {
        return NULL;
    }

    int length = WideCharToMultiByte(CP_ACP, 0, wstr, -1, NULL, 0, NULL, NULL);
    if (length == 0) {
        return NULL;
    }

    char *buffer = calloc(length, sizeof(char));

    length = WideCharToMultiByte(CP_ACP, 0, wstr, -1, buffer, length, NULL, NULL);
    if (length == 0) {
        free(buffer);
        return NULL;
    }

    return buffer;
}
