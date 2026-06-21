#ifdef __MINGW32__
#include <stddef.h>
#include <stdarg.h>

// Direct MSVCRT declarations to avoid stdio.h header conflicts
int _vsnprintf(char* s, size_t n, const char* format, va_list arg);
int _write(int fd, const void* buf, unsigned int count);

int printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    // Determine required size
    int len = _vsnprintf(NULL, 0, format, args);
    va_end(args);
    if (len <= 0) return len;

    char* buf = (char*)__builtin_alloca(len + 1);
    va_start(args, format);
    _vsnprintf(buf, len + 1, format, args);
    va_end(args);

    _write(1, buf, len);
    return len;
}

int snprintf(char* s, size_t n, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int ret = _vsnprintf(s, n, format, args);
    va_end(args);
    return ret;
}

int vsnprintf(char* s, size_t n, const char* format, va_list arg) {
    return _vsnprintf(s, n, format, arg);
}
#endif
