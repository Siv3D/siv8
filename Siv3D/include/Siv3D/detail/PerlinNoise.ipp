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
	//	curl2D
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	constexpr Vector2D<Float> BasicPerlinNoise<Float>::Sample2D::curl2D() const noexcept
	{
		return gradient.rotated90();
	}

	template <Concept::FloatingPoint Float>
	constexpr Vector2D<Float> BasicPerlinNoise<Float>::Sample3D::curl2D() const noexcept
	{
		return gradient.xy().rotated90();
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	constexpr BasicPerlinNoise<Float>::BasicPerlinNoise() noexcept
		: m_perm{151,160,137,91,90,15,
				131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,8,99,37,240,21,10,23,
				190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,57,177,33,
				88,237,149,56,87,174,20,125,136,171,168,68,175,74,165,71,134,139,48,27,166,
				77,146,158,231,83,111,229,122,60,211,133,230,220,105,92,41,55,46,245,40,244,
				102,143,54,65,25,63,161,1,216,80,73,209,76,132,187,208,89,18,169,200,196,
				135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,217,226,250,124,123,
				5,202,38,147,118,126,255,82,85,212,207,206,59,227,47,16,58,17,182,189,28,42,
				223,183,170,213,119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,
				129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,218,246,97,228,
				251,34,242,193,238,210,144,12,191,179,162,241,81,51,145,235,249,14,239,107,
				49,192,214,31,181,199,106,157,184,84,204,176,115,121,50,45,127,4,150,254,
				138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180}
	{
		std::copy_n(m_perm.begin(), 256, (m_perm.begin() + 256));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::BasicPerlinNoise(const uint64 seed)
	{
		reseed(seed);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::BasicPerlinNoise(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		reseed(urbg);
	}

	////////////////////////////////////////////////////////////////
	//
	//	reseed
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	void BasicPerlinNoise<Float>::reseed(const uint64 seed)
	{
		reseed(DefaultRNG{ seed });
	}

	template <Concept::FloatingPoint Float>
	void BasicPerlinNoise<Float>::reseed(Concept::UniformRandomBitGenerator auto&& urbg)
	{
		std::iota(m_perm.begin(), (m_perm.begin() + 256), static_cast<uint8>(0));
		Shuffle(m_perm.begin(), (m_perm.begin() + 256), urbg);
		std::copy_n(m_perm.begin(), 256, (m_perm.begin() + 256));
	}

	////////////////////////////////////////////////////////////////
	//
	//	noise
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise(const value_type x) const noexcept
	{
		return noise(x, EntropyY);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise(const value_type x, const value_type y) const noexcept
	{
		const Axis xAxis = Split(x);
		const Axis yAxis = Split(y);
		const Cell indices = cell(m_perm[xAxis.index], m_perm[xAxis.index + 1], yAxis.index, 0);
		return sample2D(indices, xAxis.fraction, xAxis.fade, yAxis);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise(const Vector2D<value_type> xy) const noexcept
	{
		return noise(xy.x, xy.y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise(const value_type x, const value_type y, const value_type z) const noexcept
	{
		const Axis xAxis = Split(x);
		const Axis yAxis = Split(y);
		const Axis zAxis = Split(z);
		const Cell indices = cell(m_perm[xAxis.index], m_perm[xAxis.index + 1], yAxis.index, zAxis.index);
		return sample3D(indices, xAxis.fraction, xAxis.fade, yAxis, zAxis);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise(const Vector3D<value_type> xyz) const noexcept
	{
		return noise(xyz.x, xyz.y, xyz.z);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchNoise
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, {}, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batchNoise(first, size.x, size.y, baseX, baseY, xStep, yStep, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, {}, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batchNoise(first, size.x, size.y, baseX, baseY, xStep, yStep, z, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	noise0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise0_1(const value_type x) const noexcept
	{
		return ScaleTo0_1(noise(x));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise0_1(const value_type x, const value_type y) const noexcept
	{
		return ScaleTo0_1(noise(x, y));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise0_1(const Vector2D<value_type> xy) const noexcept
	{
		return noise0_1(xy.x, xy.y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise0_1(const value_type x, const value_type y, const value_type z) const noexcept
	{
		return ScaleTo0_1(noise(x, y, z));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::noise0_1(const Vector3D<value_type> xyz) const noexcept
	{
		return noise0_1(xyz.x, xyz.y, xyz.z);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchNoise0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, {}, false,
			[&](const value_type n) { return convert(ScaleTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batchNoise0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, {}, false,
			[&](const value_type n) { return convert(ScaleTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batchNoise0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, z, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveSum
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSum(const value_type x, const Parameters parameters) const noexcept
	{
		return octave<false>(parameters, x);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSum(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return octave<false>(parameters, x, y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSum(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return octaveSum(xy.x, xy.y, parameters);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSum(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return octave<false>(parameters, x, y, z);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSum(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return octaveSum(xyz.x, xyz.y, xyz.z, parameters);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveSum
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSum(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSum(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSum(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSum(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSum(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSum(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveSumClamped0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSumClamped0_1(const value_type x, const Parameters parameters) const noexcept
	{
		return ClampSumTo0_1(octaveSum(x, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSumClamped0_1(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return ClampSumTo0_1(octaveSum(x, y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSumClamped0_1(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return ClampSumTo0_1(octaveSum(xy.x, xy.y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSumClamped0_1(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return ClampSumTo0_1(octaveSum(x, y, z, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveSumClamped0_1(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return ClampSumTo0_1(octaveSum(xyz.x, xyz.y, xyz.z, parameters));
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveSumClamped0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumClamped0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, false,
			[&](const value_type n) { return convert(ClampSumTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumClamped0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSumClamped0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumClamped0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, false,
			[&](const value_type n) { return convert(ClampSumTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumClamped0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSumClamped0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveMean
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean(const value_type x, const Parameters parameters) const noexcept
	{
		return octave<true>(parameters, x);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return octave<true>(parameters, x, y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return octaveMean(xy.x, xy.y, parameters);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return octave<true>(parameters, x, y, z);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return octaveMean(xyz.x, xyz.y, xyz.z, parameters);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveMean
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, true, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, true, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveMean0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean0_1(const value_type x, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMean(x, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean0_1(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMean(x, y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean0_1(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMean(xy.x, xy.y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean0_1(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMean(x, y, z, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::octaveMean0_1(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMean(xyz.x, xyz.y, xyz.z, parameters));
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveMean0_1
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, true,
			[&](const value_type n) { return convert(ScaleTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, true,
			[&](const value_type n) { return convert(ScaleTo0_1(n)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean0_1(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	noiseWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample1D BasicPerlinNoise<Float>::noiseWithGradient(const value_type x) const noexcept
	{
		const Sample2D sample = noiseWithGradient(x, EntropyY);
		return{ sample.value, sample.gradient.x };
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::noiseWithGradient(const value_type x, const value_type y) const noexcept
	{
		const Axis xAxis = Split(x);
		const Axis yAxis = Split(y);
		const Cell indices = cell(m_perm[xAxis.index], m_perm[xAxis.index + 1], yAxis.index, 0);
		return sample2D<Sample2D>(indices, xAxis.fraction, xAxis.fade, yAxis);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::noiseWithGradient(const Vector2D<value_type> xy) const noexcept
	{
		return noiseWithGradient(xy.x, xy.y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::noiseWithGradient(const value_type x, const value_type y, const value_type z) const noexcept
	{
		const Axis xAxis = Split(x);
		const Axis yAxis = Split(y);
		const Axis zAxis = Split(z);
		const Cell indices = cell(m_perm[xAxis.index], m_perm[xAxis.index + 1], yAxis.index, zAxis.index);
		return sample3D<Sample3D>(indices, xAxis.fraction, xAxis.fade, yAxis, zAxis);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::noiseWithGradient(const Vector3D<value_type> xyz) const noexcept
	{
		return noiseWithGradient(xyz.x, xyz.y, xyz.z);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchNoiseWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoiseWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batch<false, Sample2D>(first, width, height, baseX, baseY, xStep, yStep, 0, {}, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoiseWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batchNoiseWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoiseWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batch<true, Sample3D>(first, width, height, baseX, baseY, xStep, yStep, z, {}, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoiseWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batchNoiseWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, z, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	noise0_1WithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample1D BasicPerlinNoise<Float>::noise0_1WithGradient(const value_type x) const noexcept
	{
		return ScaleTo0_1(noiseWithGradient(x));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::noise0_1WithGradient(const value_type x, const value_type y) const noexcept
	{
		return ScaleTo0_1(noiseWithGradient(x, y));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::noise0_1WithGradient(const Vector2D<value_type> xy) const noexcept
	{
		return noise0_1WithGradient(xy.x, xy.y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::noise0_1WithGradient(const value_type x, const value_type y, const value_type z) const noexcept
	{
		return ScaleTo0_1(noiseWithGradient(x, y, z));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::noise0_1WithGradient(const Vector3D<value_type> xyz) const noexcept
	{
		return noise0_1WithGradient(xyz.x, xyz.y, xyz.z);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchNoise0_1WithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1WithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batch<false, Sample2D>(first, width, height, baseX, baseY, xStep, yStep, 0, {}, false,
			[&](const Sample2D& sample) { return convert(ScaleTo0_1(sample)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1WithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, Converter convert) const
	{
		batchNoise0_1WithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1WithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batch<true, Sample3D>(first, width, height, baseX, baseY, xStep, yStep, z, {}, false,
			[&](const Sample3D& sample) { return convert(ScaleTo0_1(sample)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchNoise0_1WithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z, Converter convert) const
	{
		batchNoise0_1WithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, z, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveSumWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample1D BasicPerlinNoise<Float>::octaveSumWithGradient(const value_type x, const Parameters parameters) const noexcept
	{
		return octave<false, Sample1D>(parameters, x);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveSumWithGradient(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return octave<false, Sample2D>(parameters, x, y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveSumWithGradient(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return octaveSumWithGradient(xy.x, xy.y, parameters);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveSumWithGradient(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return octave<false, Sample3D>(parameters, x, y, z);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveSumWithGradient(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return octaveSumWithGradient(xyz.x, xyz.y, xyz.z, parameters);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveSumWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false, Sample2D>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSumWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true, Sample3D>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, false, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveSumWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveSumWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveMeanWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample1D BasicPerlinNoise<Float>::octaveMeanWithGradient(const value_type x, const Parameters parameters) const noexcept
	{
		return octave<true, Sample1D>(parameters, x);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveMeanWithGradient(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return octave<true, Sample2D>(parameters, x, y);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveMeanWithGradient(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return octaveMeanWithGradient(xy.x, xy.y, parameters);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveMeanWithGradient(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return octave<true, Sample3D>(parameters, x, y, z);
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveMeanWithGradient(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return octaveMeanWithGradient(xyz.x, xyz.y, xyz.z, parameters);
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveMeanWithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMeanWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false, Sample2D>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, true, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMeanWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMeanWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMeanWithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true, Sample3D>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, true, convert);
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMeanWithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMeanWithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	octaveMean0_1WithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample1D BasicPerlinNoise<Float>::octaveMean0_1WithGradient(const value_type x, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMeanWithGradient(x, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveMean0_1WithGradient(const value_type x, const value_type y, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMeanWithGradient(x, y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample2D BasicPerlinNoise<Float>::octaveMean0_1WithGradient(const Vector2D<value_type> xy, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMeanWithGradient(xy.x, xy.y, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveMean0_1WithGradient(const value_type x, const value_type y, const value_type z, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMeanWithGradient(x, y, z, parameters));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Sample3D BasicPerlinNoise<Float>::octaveMean0_1WithGradient(const Vector3D<value_type> xyz, const Parameters parameters) const noexcept
	{
		return ScaleTo0_1(octaveMeanWithGradient(xyz.x, xyz.y, xyz.z, parameters));
	}

	////////////////////////////////////////////////////////////////
	//
	//	batchOctaveMean0_1WithGradient
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1WithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batch<false, Sample2D>(first, width, height, baseX, baseY, xStep, yStep, 0, parameters, true,
			[&](const Sample2D& sample) { return convert(ScaleTo0_1(sample)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1WithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean0_1WithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, parameters, std::move(convert));
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1WithGradient(OutputIterator first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batch<true, Sample3D>(first, width, height, baseX, baseY, xStep, yStep, z, parameters, true,
			[&](const Sample3D& sample) { return convert(ScaleTo0_1(sample)); });
	}

	template <Concept::FloatingPoint Float>
	template <class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batchOctaveMean0_1WithGradient(OutputIterator first, const Size size,
		const value_type baseX, const value_type baseY, const value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, Converter convert) const
	{
		batchOctaveMean0_1WithGradient(first, size.x, size.y, baseX, baseY, xStep, yStep, z, parameters, std::move(convert));
	}

	////////////////////////////////////////////////////////////////
	//
	//	serialize, deserialize
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	constexpr typename BasicPerlinNoise<Float>::state_type BasicPerlinNoise<Float>::serialize() const noexcept
	{
		state_type state;
		std::copy_n(m_perm.begin(), state.size(), state.begin());
		return state;
	}

	template <Concept::FloatingPoint Float>
	constexpr void BasicPerlinNoise<Float>::deserialize(const state_type& state) noexcept
	{
		std::copy(state.begin(), state.end(), m_perm.begin());
		std::copy(state.begin(), state.end(), (m_perm.begin() + 256));
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	template <Concept::FloatingPoint Float>
	constexpr BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::Fade(const value_type t) noexcept
	{
		return (t * t * t * (t * (t * 6 - 15) + 10));
	}

	template <Concept::FloatingPoint Float>
	constexpr BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::Lerp(const value_type a, const value_type b, const value_type t) noexcept
	{
		return (a + (b - a) * t);
	}

	template <Concept::FloatingPoint Float>
	template <int32 AxisIndex, class Sample>
	Sample BasicPerlinNoise<Float>::Interpolate(const Sample& a, const Sample& b, const value_type t, const value_type fade) noexcept
	{
		if constexpr (std::is_same_v<Sample, value_type>)
		{
			return Lerp(a, b, fade);
		}
		else
		{
			// 補間する勾配に、補間軸の成分だけ (b - a) * Fade'(t) を加える。
			const value_type r = (t * (t - 1));
			const value_type correction = ((b.value - a.value) * (30 * r * r));
			auto gradient = a.gradient.lerp(b.gradient, fade);

			if constexpr (AxisIndex == 0)
			{
				gradient.x += correction;
			}
			else if constexpr (AxisIndex == 1)
			{
				gradient.y += correction;
			}
			else
			{
				gradient.z += correction;
			}

			return{ Lerp(a.value, b.value, fade), gradient };
		}
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::ScaleTo0_1(const value_type x) noexcept
	{
		// 単層の絶対値の上界は 1.04。負の振幅を含む加重平均はこの範囲を超え得る。
		const value_type scaled = (x * UnitScale + value_type(0.5));
		return std::fmin(std::fmax(scaled, value_type(0)), value_type(1));
	}

	template <Concept::FloatingPoint Float>
	template <class Sample>
	Sample BasicPerlinNoise<Float>::ScaleTo0_1(Sample sample) noexcept
	{
		sample.value = ScaleTo0_1(sample.value);
		sample.gradient *= (((0 < sample.value) && (sample.value < 1)) ? UnitScale : 0);
		return sample;
	}

	template <Concept::FloatingPoint Float>
	constexpr BasicPerlinNoise<Float>::value_type BasicPerlinNoise<Float>::ClampSumTo0_1(const value_type x) noexcept
	{
		if (x <= value_type(-1.0))
		{
			return value_type(0.0);
		}
		else if (value_type(1.0) <= x)
		{
			return value_type(1.0);
		}

		return (x * value_type(0.5) + value_type(0.5));
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Axis BasicPerlinNoise<Float>::Split(const value_type x) noexcept
	{
		const value_type base = std::floor(x);
		const value_type fraction = (x - base);
		return{ (static_cast<int32>(base) & 255), fraction, Fade(fraction) };
	}

	template <Concept::FloatingPoint Float>
	BasicPerlinNoise<Float>::Cell BasicPerlinNoise<Float>::cell(const uint8 permA, const uint8 permB, const int32 iy, const int32 iz) const noexcept
	{
		// 置換表を 2 周分持つため、添字は最大 255 + 255 + 1 までそのまま使える。
		const int32 a = (permA + iy);
		const int32 b = (permB + iy);
		return{ (m_perm[a] + iz), (m_perm[b] + iz), (m_perm[a + 1] + iz), (m_perm[b + 1] + iz) };
	}

	template <Concept::FloatingPoint Float>
	const BasicPerlinNoise<Float>::Gradient2D& BasicPerlinNoise<Float>::gradient2D(const int32 index) const noexcept
	{
		// z が一定なら、上下の内積の補間結果は x, y の一次式。勾配の組ごとに係数を求めておく。
		static constexpr auto table = []()
		{
			std::array<Gradient2D, 256> result{};
			constexpr value_type w = Fade(EntropyZ);

			for (size_t i = 0; i < result.size(); ++i)
			{
				const auto& g0 = Gradients[i & 15];
				const auto& g1 = Gradients[i >> 4];
				result[i] = {
					Lerp(g0[0], g1[0], w),
					Lerp(g0[1], g1[1], w),
					Lerp(g0[2] * EntropyZ, g1[2] * (EntropyZ - 1), w)
				};
			}

			return result;
		}();

		return table[(m_perm[index] & 15) | ((m_perm[index + 1] & 15) << 4)];
	}

	template <Concept::FloatingPoint Float>
	template <class Sample>
	Sample BasicPerlinNoise<Float>::sample2D(const Cell indices,
		const value_type fx, const value_type u, const Axis y) const noexcept
	{
		const auto corner = [&](const int32 index, const value_type dx, const value_type dy) -> Sample
		{
			const auto& g = gradient2D(index);
			const value_type value = (g.x * dx + g.y * dy + g.offset);
			if constexpr (std::is_same_v<Sample, value_type>)
			{
				return value;
			}
			else
			{
				return{ value, { g.x, g.y } };
			}
		};

		const Sample a = corner(indices.aa, fx, y.fraction);
		const Sample b = corner(indices.ba, (fx - 1), y.fraction);
		const Sample c = corner(indices.ab, fx, (y.fraction - 1));
		const Sample d = corner(indices.bb, (fx - 1), (y.fraction - 1));
		return Interpolate<1>(Interpolate<0>(a, b, fx, u), Interpolate<0>(c, d, fx, u), y.fraction, y.fade);
	}

	template <Concept::FloatingPoint Float>
	template <class Sample>
	Sample BasicPerlinNoise<Float>::sample3D(const Cell indices,
		const value_type fx, const value_type u, const Axis y, const Axis z) const noexcept
	{
		const auto corner = [&](const int32 index, const value_type dx, const value_type dy, const value_type dz) -> Sample
		{
			const auto g = Gradients[m_perm[index] & 15];
			const value_type value = (g[0] * dx + g[1] * dy + g[2] * dz);
			if constexpr (std::is_same_v<Sample, value_type>)
			{
				return value;
			}
			else
			{
				return{ value, { g[0], g[1], g[2] } };
			}
		};

		const auto plane = [&] SIV3D_ALWAYS_INLINE (const int32 offset, const value_type dz)
		{
			const Sample a = corner((indices.aa + offset), fx, y.fraction, dz);
			const Sample b = corner((indices.ba + offset), (fx - 1), y.fraction, dz);
			const Sample c = corner((indices.ab + offset), fx, (y.fraction - 1), dz);
			const Sample d = corner((indices.bb + offset), (fx - 1), (y.fraction - 1), dz);
			return Interpolate<1>(Interpolate<0>(a, b, fx, u), Interpolate<0>(c, d, fx, u), y.fraction, y.fade);
		};

		return Interpolate<2>(plane(0, z.fraction), plane(1, (z.fraction - 1)), z.fraction, z.fade);
	}

	template <Concept::FloatingPoint Float>
	template <class Sample>
	Sample BasicPerlinNoise<Float>::Scale(Sample sample, const value_type scale) noexcept
	{
		if constexpr (std::is_same_v<Sample, value_type>)
		{
			return (sample * scale);
		}
		else
		{
			return{ (sample.value * scale), (sample.gradient * scale) };
		}
	}

	template <Concept::FloatingPoint Float>
	template <bool Normalize, class Sample, class... Coords>
	Sample BasicPerlinNoise<Float>::octave(const Parameters parameters, Coords... coords) const noexcept
	{
		Sample result{};
		value_type amplitude = 1;
		value_type gradientAmplitude = 1;
		value_type sum = 0;

		for (int32 i = 0; i < parameters.octaves; ++i)
		{
			if constexpr (std::is_same_v<Sample, value_type>)
			{
				result += (noise(coords...) * amplitude);
			}
			else
			{
				const Sample sample = noiseWithGradient(coords...);
				result.value += (sample.value * amplitude);
				result.gradient += (sample.gradient * gradientAmplitude);
				// 入力座標で微分するため、各層の振幅に周波数を掛ける。
				gradientAmplitude *= (2 * parameters.persistence);
			}

			if constexpr (Normalize)
			{
				sum += amplitude;
			}

			((coords *= 2), ...);
			amplitude *= parameters.persistence;
		}

		if constexpr (Normalize)
		{
			return ((parameters.octaves <= 0) ? Sample{} : Scale(result, (value_type(1) / sum)));
		}
		else
		{
			return result;
		}
	}

	template <Concept::FloatingPoint Float>
	void BasicPerlinNoise<Float>::prepareX(XCache* cache, const int32 width, const value_type baseX, const value_type xStep) const noexcept
	{
		for (int32 x = 0; x < width; ++x)
		{
			const Axis axis = Split(baseX + (static_cast<value_type>(x) * xStep));
			cache[x] = { axis.fraction, axis.fade, 0, m_perm[axis.index], m_perm[axis.index + 1] };
		}

		// 刻みが小さい層だけ、同じ格子を使う区間の終端を記録する。
		if (std::abs(xStep) <= value_type(0.25))
		{
			for (int32 start = 0; start < width; )
			{
				int32 end = (start + 1);
				while ((end < width) && (cache[start].permA == cache[end].permA) && (cache[start].permB == cache[end].permB))
				{
					++end;
				}

				cache[start].end = end;
				start = end;
			}
		}
	}

	template <Concept::FloatingPoint Float>
	template <bool Is3D, class Sample>
	void BasicPerlinNoise<Float>::generateRow(const XCache* cache, const int32 width, const Axis y, const Axis z,
		Sample* row, const bool firstLayer, const value_type amplitude, const value_type gradientAmplitude) const noexcept
	{
		const auto indicesAt = [&](const int32 x)
		{
			return cell(cache[x].permA, cache[x].permB, y.index, z.index);
		};

		const auto writeSample = [&] SIV3D_ALWAYS_INLINE (const int32 x, const Cell indices)
		{
			Sample sample;
			if constexpr (Is3D)
			{
				sample = sample3D<Sample>(indices, cache[x].fraction, cache[x].fade, y, z);
			}
			else
			{
				sample = sample2D<Sample>(indices, cache[x].fraction, cache[x].fade, y);
			}

			if (firstLayer)
			{
				row[x] = sample;
			}
			else if constexpr (std::is_same_v<Sample, value_type>)
			{
				row[x] += (sample * amplitude);
			}
			else
			{
				row[x].value += (sample.value * amplitude);
				row[x].gradient += (sample.gradient * gradientAmplitude);
			}
		};

		if (cache[0].end == 0)
		{
			for (int32 x = 0; x < width; ++x)
			{
				writeSample(x, indicesAt(x));
			}
		}
		else
		{
			for (int32 x = 0; x < width; )
			{
				const Cell indices = indicesAt(x);
				const int32 end = cache[x].end;
				for (; x < end; ++x)
				{
					writeSample(x, indices);
				}
			}
		}
	}

	template <Concept::FloatingPoint Float>
	template <bool Is3D, class Sample, class OutputIterator, class Converter>
	void BasicPerlinNoise<Float>::batch(OutputIterator& first, const int32 width, const int32 height,
		const value_type baseX, const value_type baseY, value_type xStep, const value_type yStep, const value_type z,
		const Parameters parameters, const bool normalize, Converter&& convert) const
	{
		if ((width <= 0) || (height <= 0))
		{
			return;
		}

		const int32 octaves = parameters.octaves;
		if (octaves <= 0)
		{
			const size_t count = (static_cast<size_t>(width) * static_cast<size_t>(height));
			for (size_t i = 0; i < count; ++i)
			{
				*first = convert(Sample{});
				++first;
			}
			return;
		}

		// 各層の X キャッシュを連続配置し、1 行ずつオクターブ順に加算する。
		Array<XCache> cache(static_cast<size_t>(width) * static_cast<size_t>(octaves));
		value_type sum = 0;
		value_type amplitude = 1;
		value_type x = baseX;
		XCache* layer = cache.data();
		for (int32 i = 0; i < octaves; ++i)
		{
			prepareX(layer, width, x, xStep);
			layer += width;
			x *= 2;
			xStep *= 2;
			sum += amplitude;
			amplitude *= parameters.persistence;
		}

		const value_type scale = (normalize ? (value_type(1) / sum) : value_type(1));
		Array<Sample> row(static_cast<size_t>(width));
		for (int32 y = 0; y < height; ++y)
		{
			value_type currentY = (baseY + (static_cast<value_type>(y) * yStep));
			value_type currentZ = z;
			layer = cache.data();
			amplitude = 1;
			value_type gradientAmplitude = 1;
			for (int32 i = 0; i < octaves; ++i)
			{
				const Axis zAxis = (Is3D ? Split(currentZ) : Axis{});
				generateRow<Is3D>(layer, width, Split(currentY), zAxis, row.data(), (i == 0), amplitude, gradientAmplitude);

				layer += width;
				currentY *= 2;
				currentZ *= 2;
				amplitude *= parameters.persistence;
				if constexpr (not std::is_same_v<Sample, value_type>)
				{
					gradientAmplitude *= (2 * parameters.persistence);
				}
			}

			for (const auto& sample : row)
			{
				*first = convert(Scale(sample, scale));
				++first;
			}
		}
	}
}
