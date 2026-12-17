#include "kaf.h"
#include "KafCore_FileUtils.h"
#include "KafCore_InitConfig.h"
#include "KafCore_LifeCycle.h"
#include "KafCore_Runtime.h"


#ifdef HAVE_UNISTD_H
#  include <unistd.h>             // close()
#endif
#ifdef _WINDOWS
#  include <windows.h>
#  include <bcrypt.h>
#else
#  include <fcntl.h>              // O_RDONLY
#  ifdef HAVE_SYS_STAT_H
#    include <sys/stat.h>
#  endif
#  ifdef HAVE_LINUX_RANDOM_H
#    include <linux/random.h>     // GRND_NONBLOCK
#  endif
#  if defined(HAVE_SYS_RANDOM_H) && (defined(HAVE_GETRANDOM) || defined(HAVE_GETENTROPY))
#    include <sys/random.h>       // getrandom()
#  endif
#  if !defined(HAVE_GETRANDOM) && defined(HAVE_GETRANDOM_SYSCALL)
#    include <sys/syscall.h>      // SYS_getrandom
#  endif
#endif



// 49
#ifdef _WINDOWS

static KafIntT win32_urandom(unsigned char *_buffer, KafSizeT _size,
	KafIntT _raise) { // 53
	while (_size > 0)
	{
		DWORD chunk = (DWORD)KAF_MIN(_size, KAF_DWORD_MAX);
		NTSTATUS status = BCryptGenRandom(nullptr, _buffer, chunk, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
		if (!BCRYPT_SUCCESS(status)) {
			/* BCryptGenRandom() failed */
			if (_raise) {
				//kafErr_setFromWindowsErr(0);
			}
			return -1;
		}
		_buffer += chunk;
		_size -= chunk;
	}
	return 0;
}

#else /* !_WINDOWS */ // 73



#define URANDOM_CACHE (_kafRuntime_.kafHashState.urandomCache) // 271

static KafIntT dev_urandom(char *buffer,
	KafSizeT size, KafIntT raise) { // 300
	KafIntT fd{};
	KafSizeT n{};

	if (raise) {
		class KafStatStruct st{};
		KafIntT fstat_result{};

		if (URANDOM_CACHE.fd >= 0) {
			KAF_BEGIN_ALLOW_THREADS
				fstat_result = _kafFStat_noraise(URANDOM_CACHE.fd, &st);
			KAF_END_ALLOW_THREADS

				if (fstat_result
					or st.st_dev != URANDOM_CACHE.st_dev
					or st.st_ino != URANDOM_CACHE.st_ino) {
					URANDOM_CACHE.fd = -1;
				}
		}
		if (URANDOM_CACHE.fd >= 0)
			fd = URANDOM_CACHE.fd;
		else {
			fd = _kaf_open("/dev/urandom", O_RDONLY);
			if (fd < 0) {
				if (errno == ENOENT || errno == ENXIO ||
					errno == ENODEV || errno == EACCES) {
					//kafErr_setString(_kafExcNotImplementedError_,
					//	"/dev/urandom (or equivalent) not found");
				}
				return -1;
			}
			if (URANDOM_CACHE.fd >= 0) {
				close(fd);
				fd = URANDOM_CACHE.fd;
			}
			else {
				if (_kaf_fStat(fd, &st)) {
					close(fd);
					return -1;
				}
				else {
					URANDOM_CACHE.fd = fd;
					URANDOM_CACHE.st_dev = st.st_dev;
					URANDOM_CACHE.st_ino = st.st_ino;
				}
			}
		}

		do {
			n = _kaf_read(fd, buffer, (KafUSizeT)size);
			if (n == -1)
				return -1;
			if (n == 0) {
				kafErr_format(_kafExcRuntimeError_,
					"فشل في قراءة %zi ثمانية من /dev/urandom",
					size);
				return -1;
			}

			buffer += n;
			size -= n;
		} while (0 < size);
	}
	else {
		fd = _kafOpen_noraise("/dev/urandom", O_RDONLY);
		if (fd < 0) {
			return -1;
		}

		while (0 < size)
		{
			do {
				n = read(fd, buffer, (KafUSizeT)size);
			} while (n < 0 and errno == EINTR);

			if (n <= 0) {
				/* stop on error or if read(size) returned 0 */
				close(fd);
				return -1;
			}

			buffer += n;
			size -= n;
		}
		close(fd);
	}
	return 0;
}



#endif /* !_WINDOWS */ // 409



static KafIntT kaf_urandom(void *_buffer, KafSizeT _size,
	KafIntT _blocking, KafIntT _raise) { // 476
#if defined(KAF_GETRANDOM) or defined(KAF_GETENTROPY)
	KafIntT res{};
#endif

	if (_size < 0) {
		if (_raise) {
			kafErr_format(_kafExcValueError_,
				"negative argument not allowed");
		}
		return -1;
	}

	if (_size == 0) {
		return 0;
	}

#ifdef _WINDOWS
	return win32_urandom((unsigned char *)_buffer, _size, _raise);
#else

#if defined(KAF_GETRANDOM) or defined(KAF_GETENTROPY)
	if (HAVE_GETENTRYPY_GETRANDOM_RUNTIME) {
	#ifdef KAF_GETRANDOM
		res = kaf_getRandom(_buffer, _size, _blocking, _raise);
	#else
		res = kaf_getEntropy(_buffer, _size, _raise);
	#endif
		if (res < 0) {
			return -1;
		}
		if (res == 1) {
			return 0;
		}
	}
#endif

	return dev_urandom((char*)_buffer, _size, _raise);
#endif
}




KafIntT _kafOS_uRandomNonBlock(void *_buffer, KafSizeT _size) { // 544
	return kaf_urandom(_buffer, _size, 0, 1);
}
