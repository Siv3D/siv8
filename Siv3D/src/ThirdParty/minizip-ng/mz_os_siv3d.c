/* Siv3D only uses minizip-ng with custom streams. Keep filesystem I/O
   outside minizip-ng and fail closed if the Windows CNG RNG fails. */
#include "mz.h"
#include "mz_os.h"

int32_t mz_os_is_dir_separator(char c) {
#ifdef _WIN32
    return c == '/' || c == '\\';
#else
    return c == '/';
#endif
}

#ifdef _WIN32
int32_t mz_os_rand(uint8_t *buf, int32_t size) {
    (void)buf;
    (void)size;
    return MZ_CRYPT_ERROR;
}
#endif
