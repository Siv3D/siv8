// macOS-only fault injection. Loaded only by run-binary-writer-checks.sh.
# include <atomic>
# include <cerrno>
# include <chrono>
# include <condition_variable>
# include <cstdio>
# include <cstdlib>
# include <cstring>
# include <fcntl.h>
# include <limits.h>
# include <mutex>
# include <string_view>

namespace
{
	struct Fault
	{
		char path[PATH_MAX]{};
		int kind = 0; // 1: failed write, 2: short write, 3: flush, 4: close
		int hits = 0;
	};

	// Exact-file faults stay on the calling thread.
	thread_local Fault fault;

	// A separate one-shot probe for files whose names are generated on a worker.
	struct StagedFault
	{
		std::atomic<int> kind{ 0 }; // 1..4 as above, 5: hold write, 6: hold close
		std::mutex mutex;
		std::condition_variable changed;
		char directory[PATH_MAX]{};
		unsigned generation = 0;
		bool hit = false;
		bool timedOut = false;
	} staged;

	enum class Operation { Write, Flush, Close };

	bool Matches(const int kind, const Operation operation)
	{
		switch (operation)
		{
		case Operation::Write: return ((kind == 1) || (kind == 2) || (kind == 5));
		case Operation::Flush: return (kind == 3);
		case Operation::Close: return ((kind == 4) || (kind == 6));
		}
		return false;
	}

	int Consume(std::FILE* file, const Operation operation)
	{
		const int kind = staged.kind;
		const bool local = Matches(fault.kind, operation);
		const bool shared = Matches(kind, operation);
		if ((not file) || ((not local) && (not shared))) { return 0; }

		char path[PATH_MAX]{};
		const int saved = errno;
		const int result = ::fcntl(::fileno(file), F_GETPATH, path);
		errno = saved;
		if (result != 0) { return 0; }
		if (local && (std::strcmp(path, fault.path) == 0))
		{
			const int action = fault.kind;
			fault.kind = 0;
			++fault.hits;
			return action;
		}
		if (not shared) { return 0; }

		const std::string_view absolute{ path };
		const auto slash = absolute.rfind('/');
		if ((slash == absolute.npos) || (not absolute.substr(slash + 1).starts_with(".siv3d-"))) { return 0; }

		std::unique_lock lock{ staged.mutex };
		if ((staged.kind != kind) || (absolute.substr(0, slash) != staged.directory)) { return 0; }
		staged.kind = 0;
		staged.hit = true;
		staged.changed.notify_all();
		if (kind <= 4) { return kind; }

		// Release or re-arming must also wake a previous probe during unwinding.
		const auto generation = staged.generation;
		if (not staged.changed.wait_for(lock, std::chrono::seconds{ 15 },
			[&] { return (staged.generation != generation); }))
		{
			staged.timedOut = true;
		}
		return 0;
	}

	size_t Write(const void* data, const size_t size, const size_t count, std::FILE* file)
	{
		const auto real = &std::fwrite;
		const int kind = ((size && count) ? Consume(file, Operation::Write) : 0);
		if (kind == 1)
		{
			errno = ENOSPC;
			return 0;
		}
		if (kind == 2)
		{
			const size_t written = real(data, size, (count / 2), file);
			errno = ENOSPC;
			return written;
		}
		return real(data, size, count, file);
	}

	int Flush(std::FILE* file)
	{
		const auto real = &std::fflush;
		const bool fail = (Consume(file, Operation::Flush) == 3);
		const int result = real(file);
		if (fail) { errno = ENOSPC; return EOF; }
		return result;
	}

	int Close(std::FILE* file)
	{
		const auto real = &std::fclose;
		const bool fail = (Consume(file, Operation::Close) == 4);
		// Always close the real descriptor, including the injected failure case.
		const int result = real(file);
		if (fail) { errno = ENOSPC; return EOF; }
		return result;
	}
}

extern "C" void Siv3DWriterCheckArm(const char* path, const int kind)
{
	fault = {};
	std::strncpy(fault.path, path, (sizeof(fault.path) - 1));
	fault.kind = kind;
}

extern "C" int Siv3DWriterCheckHits()
{
	return fault.hits;
}

extern "C" bool Siv3DStagedWriterArm(const char* directory, const int kind)
{
	char resolved[PATH_MAX]{};
	if ((kind < 1) || (6 < kind) || (not directory) || (not ::realpath(directory, resolved))) { return false; }
	const std::lock_guard lock{ staged.mutex };
	++staged.generation;
	std::strcpy(staged.directory, resolved);
	staged.hit = staged.timedOut = false;
	staged.kind = kind;
	staged.changed.notify_all();
	return true;
}

extern "C" bool Siv3DStagedWriterWait()
{
	std::unique_lock lock{ staged.mutex };
	const auto generation = staged.generation;
	return staged.changed.wait_for(lock, std::chrono::seconds{ 5 },
		[&] { return (staged.hit || (staged.generation != generation)); }) && staged.hit;
}

extern "C" void Siv3DStagedWriterRelease()
{
	const std::lock_guard lock{ staged.mutex };
	staged.kind = 0;
	++staged.generation;
	staged.changed.notify_all();
}

extern "C" int Siv3DStagedWriterHits()
{
	const std::lock_guard lock{ staged.mutex };
	return staged.hit;
}

extern "C" bool Siv3DStagedWriterTimedOut()
{
	const std::lock_guard lock{ staged.mutex };
	return staged.timedOut;
}

// dyld's interpose section contains replacement/original address pairs.
__attribute__((used))
static const struct
{
	const void* replacement;
	const void* original;
} Interpositions[] __attribute__((section("__DATA,__interpose"))) = {
	{ reinterpret_cast<const void*>(&Write), reinterpret_cast<const void*>(&std::fwrite) },
	{ reinterpret_cast<const void*>(&Flush), reinterpret_cast<const void*>(&std::fflush) },
	{ reinterpret_cast<const void*>(&Close), reinterpret_cast<const void*>(&std::fclose) },
};
