//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once

namespace s3d
{
	namespace detail
	{
	# if SIV3D_PLATFORM(WINDOWS)

		// Catch outside each serial chunk to keep exception handling out of the element loop.
		template <class Container, class ProcessChunk>
		auto ArrayParallelChunks(Container& container, ProcessChunk processChunk)
		{
			const size_t size = container.size();
			if (size <= 1)
			{
				return processChunk(container.begin(), container.end());
			}

			// Give uneven callbacks room to rebalance while keeping short loops contiguous.
			constexpr size_t TargetChunkSize = 64;
			const size_t threads = Threading::GetConcurrency();
			const size_t bySize = ((size / TargetChunkSize) + static_cast<size_t>((size % TargetChunkSize) != 0));
			const size_t limit = Min<size_t>((threads * 32), std::numeric_limits<uint32>::max());
			const auto chunkCount = static_cast<uint32>(Min(size, limit, Max(threads, bySize)));
			const auto indices = std::views::iota(uint32{ 0 }, chunkCount);
			const size_t width = (size / chunkCount);
			const size_t extra = (size % chunkCount);
			const auto begin = container.begin();

			std::atomic_flag claimed{};
			std::exception_ptr exception;
			using Result = decltype(processChunk(begin, begin));
			const auto visit = [&](const size_t index) noexcept -> Result
			{
				try
				{
					const auto first = (begin + (index * width + Min(index, extra)));
					const auto last = (first + (width + static_cast<size_t>(index < extra)));
					return processChunk(first, last);
				}
				catch (...)
				{
					if (not claimed.test_and_set(std::memory_order_relaxed))
					{
						exception = std::current_exception();
					}
					return Result();
				}
			};

			[[maybe_unused]] isize count = 0;
			if constexpr (std::is_void_v<Result>)
			{
				std::for_each(std::execution::par, indices.begin(), indices.end(), visit);
			}
			else
			{
				count = std::transform_reduce(std::execution::par, indices.begin(), indices.end(), isize{ 0 }, std::plus<>{}, visit);
			}

			// The parallel algorithm has joined all workers, including the writer of exception.
			if (exception)
			{
				std::rethrow_exception(exception);
			}
			if constexpr (not std::is_void_v<Result>)
			{
				return count;
			}
		}

	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	parallel_count_if
	//
	////////////////////////////////////////////////////////////////

	template <class Type, class Allocator>
	template <class Fty>
	isize Array<Type, Allocator>::parallel_count_if(Fty f) const
		requires std::predicate<Fty&, const value_type&>
	{
		// The same callable object is shared by all worker threads.
		// Concurrent access to the callable and its referenced state must be synchronized by the caller.
		const auto function = std::ref(f);

	# if SIV3D_PLATFORM(WINDOWS)

		if constexpr (noexcept(static_cast<bool>(std::invoke(f, std::declval<const value_type&>()))))
		{
			return std::count_if(std::execution::par, m_container.begin(), m_container.end(), function);
		}
		else
		{
			return detail::ArrayParallelChunks(m_container, [function](auto first, auto last) -> isize
			{
				return std::count_if(first, last, function);
			});
		}

	# else

		if (m_container.empty())
		{
			return 0;
		}

		const size_t numThreads = Threading::GetConcurrency();

		if (numThreads <= 1)
		{
			return std::count_if(m_container.begin(), m_container.end(), function);
		}

		const size_t containerSize = m_container.size();
		const size_t countPerThread = ((containerSize / numThreads)
			+ static_cast<size_t>((containerSize % numThreads) != 0));

		Array<std::future<isize>> tasks;
		tasks.reserve(numThreads - 1);

		auto it = m_container.begin();
		size_t countLeft = containerSize;

		for (size_t i = 0; i < (numThreads - 1); ++i)
		{
			const size_t n = Min(countPerThread, countLeft);

			if (n == 0)
			{
				break;
			}

			const auto first = it;
			const auto last = (it + n);

			tasks.emplace_back(std::async(std::launch::async, [first, last, function]()
			{
				return std::count_if(first, last, function);
			}));

			it = last;
			countLeft -= n;
		}

		isize result = 0;
		
		if (countLeft)
		{
			result = std::count_if(it, (it + countLeft), function);
		}

		for (auto& task : tasks)
		{
			result += task.get();
		}

		return result;

	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	parallel_each
	//
	////////////////////////////////////////////////////////////////

	namespace detail
	{
		template <class Container, class Fty>
		void ArrayParallelEach(Container& container, Fty& f)
		{
			// The same callable object is shared by all worker threads.
			// Concurrent access to the callable and its referenced state must be synchronized by the caller.
			const auto function = std::ref(f);

		# if SIV3D_PLATFORM(WINDOWS)

			using Reference = decltype(*container.begin());
			if constexpr (noexcept(static_cast<void>(std::invoke(f, std::declval<Reference>()))))
			{
				std::for_each(std::execution::par, container.begin(), container.end(), function);
			}
			else
			{
				ArrayParallelChunks(container, [function](auto first, auto last)
				{
					std::for_each(first, last, function);
				});
			}

		# else

			if (container.empty())
			{
				return;
			}

			const size_t numThreads = Threading::GetConcurrency();

			if (numThreads <= 1)
			{
				std::for_each(container.begin(), container.end(), function);
				return;
			}

			const size_t containerSize = container.size();
			const size_t countPerThread = ((containerSize / numThreads)
				+ static_cast<size_t>((containerSize % numThreads) != 0));

			Array<std::future<void>> tasks;
			tasks.reserve(numThreads - 1);

			auto it = container.begin();
			size_t countLeft = containerSize;

			for (size_t i = 0; i < (numThreads - 1); ++i)
			{
				const size_t n = Min(countPerThread, countLeft);

				if (n == 0)
				{
					break;
				}

				const auto first = it;
				const auto last = (it + n);

				tasks.emplace_back(std::async(std::launch::async, [first, last, function]()
				{
					std::for_each(first, last, function);
				}));

				it = last;
				countLeft -= n;
			}

			if (countLeft)
			{
				std::for_each(it, (it + countLeft), function);
			}

			for (auto& task : tasks)
			{
				task.get();
			}

		# endif
		}
	}

	template <class Type, class Allocator>
	template <class Fty>
	void Array<Type, Allocator>::parallel_each(Fty f)
		requires std::invocable<Fty&, value_type&>
	{
		detail::ArrayParallelEach(m_container, f);
	}

	template <class Type, class Allocator>
	template <class Fty>
	void Array<Type, Allocator>::parallel_each(Fty f) const
		requires std::invocable<Fty&, const value_type&>
	{
		detail::ArrayParallelEach(m_container, f);
	}

	////////////////////////////////////////////////////////////////
	//
	//	parallel_map
	//
	////////////////////////////////////////////////////////////////

	namespace detail
	{
		template <class Source, class Fty>
		auto ArrayParallelMap(const Source& source, Fty& f)
		{
			using Result = std::decay_t<std::invoke_result_t<Fty&, const typename Source::value_type&>>;
			const size_t size = source.size();
			const size_t workers = Min(size, Threading::GetConcurrency());

			if (workers <= 1)
			{
				return source.map(std::ref(f));
			}

			// All workers share f. Futures are destroyed before any referenced local storage.
			const auto function = std::ref(f);
			const size_t batchSize = (size / workers);
			const size_t extra = (size % workers);

			if constexpr (std::is_trivially_default_constructible_v<Result> && std::is_move_assignable_v<Result>)
			{
				// Keep the single-allocation path for scalar and other cheap result types.
				Array<Result> result(size);
				Array<std::future<void>> tasks;
				tasks.reserve(workers - 1);
				auto src = source.begin();
				auto dst = result.begin();

				for (size_t i = 0; i < (workers - 1); ++i)
				{
					const size_t count = (batchSize + static_cast<size_t>(i < extra));
					tasks.emplace_back(std::async(std::launch::async, [src, dst, count, function]() mutable
					{
						for (size_t j = 0; j < count; ++j)
						{
							*dst++ = function(*src++);
						}
					}));
					src += count;
					dst += count;
				}

				while (src != source.end())
				{
					*dst++ = function(*src++);
				}
				for (auto& task : tasks)
				{
					task.get();
				}
				return result;
			}
			else
			{
				Array<Result> result(Arg::reserve = size);
				Array<std::future<Array<Result>>> tasks;
				tasks.reserve(workers - 1);
				auto src = source.begin();

				const auto buildChunk = [function](auto first, const size_t count)
				{
					Array<Result> chunk(Arg::reserve = count);
					for (size_t j = 0; j < count; ++j)
					{
						chunk.push_back(function(*first++));
					}
					return chunk;
				};

				for (size_t i = 0; i < (workers - 1); ++i)
				{
					const size_t count = (batchSize + static_cast<size_t>(i < extra));
					tasks.emplace_back(std::async(std::launch::async, buildChunk, src, count));
					src += count;
				}

				auto tail = buildChunk(src, static_cast<size_t>(source.end() - src));
				for (auto& task : tasks)
				{
					auto chunk = task.get();
					for (auto& value : chunk)
					{
						result.push_back(std::move(value));
					}
				}
				for (auto& value : tail)
				{
					result.push_back(std::move(value));
				}
				return result;
			}
		}
	}

	template <class Type, class Allocator>
	template <class Fty>
	auto Array<Type, Allocator>::parallel_map(Fty f) const
		requires detail::ArrayMapFunction<Fty, value_type>
	{
		return detail::ArrayParallelMap(*this, f);
	}

}
