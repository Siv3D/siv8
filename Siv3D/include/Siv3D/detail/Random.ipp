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
	////////////////////////////////////////////////////////////////
	//
	//	Reseed
	//
	////////////////////////////////////////////////////////////////

	template <class SeedSequence>
	void Reseed(SeedSequence&& seedSequence) noexcept
	{
		GetDefaultRNG().seed(std::forward<SeedSequence>(seedSequence));
	}

	////////////////////////////////////////////////////////////////
	//
	//	Random
	//
	////////////////////////////////////////////////////////////////

	double Random(Concept::UniformRandomBitGenerator auto&& urbg) noexcept
	{
		if constexpr (std::is_same_v<std::decay_t<decltype(urbg)>, DefaultRNG>)
		{
			return urbg.generateReal();
		}
		else
		{
			return RandomClosedOpen(0.0, 1.0, urbg);
		}
	}

	template <Concept::Number Number>
	Number Random(const Number min, const Number max)
	{
		if constexpr (std::is_integral_v<Number>)
		{
			return absl::Uniform(absl::IntervalClosed, GetDefaultRNG(), min, max);
		}
		else
		{
			return absl::Uniform(absl::IntervalClosedOpen, GetDefaultRNG(), min, max);
		}
	}

	template <Concept::Number Number>
	Number Random(const Number min, const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		if constexpr (std::is_integral_v<Number>)
		{
			return absl::Uniform(absl::IntervalClosed, urbg, min, max);
		}
		else
		{
			return absl::Uniform(absl::IntervalClosedOpen, urbg, min, max);
		}
	}

	template <Concept::Number Number>
	Number Random(const Number max)
	{
		return Random(max, GetDefaultRNG());
	}

	template <Concept::Number Number>
	Number Random(const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return Random<Number>(0, max, urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomOpen
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Number Number>
	Number RandomOpen(const Number min, const Number max)
	{
		return absl::Uniform(absl::IntervalOpen, GetDefaultRNG(), min, max);
	}

	template <Concept::Number Number>
	Number RandomOpen(const Number min, const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalOpen, urbg, min, max);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomClosed
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Number Number>
	Number RandomClosed(const Number min, const Number max)
	{
		return absl::Uniform(absl::IntervalClosed, GetDefaultRNG(), min, max);
	}

	template <Concept::Number Number>
	Number RandomClosed(const Number min, const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosed, urbg, min, max);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomOpenClosed
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Number Number>
	Number RandomOpenClosed(const Number min, const Number max)
	{
		return absl::Uniform(absl::IntervalOpenClosed, GetDefaultRNG(), min, max);
	}

	template <Concept::Number Number>
	Number RandomOpenClosed(const Number min, const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalOpenClosed, urbg, min, max);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomClosedOpen
	//
	////////////////////////////////////////////////////////////////

	template <Concept::Number Number>
	Number RandomClosedOpen(const Number min, const Number max)
	{
		return absl::Uniform(absl::IntervalClosedOpen, GetDefaultRNG(), min, max);
	}

	template <Concept::Number Number>
	Number RandomClosedOpen(const Number min, const Number max, Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosedOpen, urbg, min, max);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomBool
	//
	////////////////////////////////////////////////////////////////

	inline bool RandomBool(const double p) noexcept
	{
		return absl::Bernoulli(GetDefaultRNG(), p);
	}

	bool RandomBool(const double p, Concept::UniformRandomBitGenerator auto&& urbg) noexcept
	{
		return absl::Bernoulli(urbg, p);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint8
	//
	////////////////////////////////////////////////////////////////

	inline uint8 RandomUint8()
	{
		return absl::Uniform<uint8>(GetDefaultRNG());
	}

	uint8 RandomUint8(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform<uint8>(urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint16
	//
	////////////////////////////////////////////////////////////////

	inline uint16 RandomUint16()
	{
		return absl::Uniform<uint16>(GetDefaultRNG());
	}

	uint16 RandomUint16(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform<uint16>(urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint32
	//
	////////////////////////////////////////////////////////////////

	inline uint32 RandomUint32()
	{
		return absl::Uniform<uint32>(GetDefaultRNG());
	}

	uint32 RandomUint32(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform<uint32>(urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomUint64
	//
	////////////////////////////////////////////////////////////////

	inline uint64 RandomUint64()
	{
		return absl::Uniform<uint64>(GetDefaultRNG());
	}

	uint64 RandomUint64(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform<uint64>(urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt8
	//
	////////////////////////////////////////////////////////////////

	inline int8 RandomInt8()
	{
		return RandomInt8(GetDefaultRNG());
	}

	int8 RandomInt8(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosed, urbg, Smallest<int8>, Largest<int8>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt16
	//
	////////////////////////////////////////////////////////////////

	inline int16 RandomInt16()
	{
		return RandomInt16(GetDefaultRNG());
	}

	int16 RandomInt16(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosed, urbg, Smallest<int16>, Largest<int16>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt32
	//
	////////////////////////////////////////////////////////////////

	inline int32 RandomInt32()
	{
		return RandomInt32(GetDefaultRNG());
	}

	int32 RandomInt32(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosed, urbg, Smallest<int32>, Largest<int32>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	RandomInt64
	//
	////////////////////////////////////////////////////////////////

	inline int64 RandomInt64()
	{
		return RandomInt64(GetDefaultRNG());
	}

	int64 RandomInt64(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		return absl::Uniform(absl::IntervalClosed, urbg, Smallest<int64>, Largest<int64>);
	}
}
