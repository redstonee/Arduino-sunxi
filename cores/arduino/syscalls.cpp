#include "Arduino.h"

#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

extern "C"
{

    __attribute__((weak)) ssize_t _write(int fd, const void *data, size_t size)
    {
        if (fd != STDOUT_FILENO && fd != STDERR_FILENO)
        {
            errno = EBADF;
            return -1;
        }
        if (size == 0)
        {
            return 0;
        }
        const auto written = SERIAL_PORT_HARDWARE.write(static_cast<const uint8_t *>(data), size);
        if (written)
        {
            return written;
        }
        errno = EIO;
        return -1;
    }

    __attribute__((weak)) ssize_t _read(int fd, void *data, size_t size)
    {
        if (fd != STDIN_FILENO)
        {
            errno = EBADF;
            return -1;
        }
        if (size == 0)
        {
            return 0;
        }
        auto *bytes = static_cast<uint8_t *>(data);
        size_t count = 0;
        while (count < size)
        {
            const int next = SERIAL_PORT_HARDWARE.read();
            if (next < 0)
            {
                break;
            }
            bytes[count++] = next;
        }
        if (count)
        {
            return count;
        }
        errno = EAGAIN;
        return -1;
    }

    __attribute__((weak)) int _isatty(int fd)
    {
        if (fd >= STDIN_FILENO && fd <= STDERR_FILENO)
        {
            return 1;
        }
        errno = EBADF;
        return 0;
    }

    __attribute__((weak)) int _fstat(int fd, struct stat *info)
    {
        if (!_isatty(fd))
        {
            return -1;
        }
        *info = {};
        info->st_mode = S_IFCHR;
        return 0;
    }

    __attribute__((weak)) off_t _lseek(int fd, off_t, int)
    {
        if (_isatty(fd))
        {
            errno = ESPIPE;
        }
        return -1;
    }

    __attribute__((weak)) int _close(int)
    {
        errno = EBADF;
        return -1;
    }

    __attribute__((weak)) int _getpid()
    {
        return 1;
    }

    __attribute__((weak)) int _kill(int, int)
    {
        errno = EINVAL;
        return -1;
    }

} // extern "C"
