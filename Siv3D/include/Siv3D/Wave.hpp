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
# include <span>
# include "Array.hpp"
# include "WaveView.hpp"
# include "StereoSamples.hpp"
# include "Duration.hpp"
# include "IReader.hpp"
# include "Blob.hpp"
# include "PredefinedNamedParameter.hpp"
# include "AudioFormat.hpp"
# include "GMInstrument.hpp"
# include "MIDIKey.hpp"
# include "WAVSaveFormat.hpp"
# include "AIFFSaveFormat.hpp"
# include "FLACSaveFormat.hpp"
# include "OggVorbisQuality.hpp"
# include "OpusQuality.hpp"
# include "AACQuality.hpp"
# include "MP3Quality.hpp"

namespace s3d
{
	namespace detail
	{
		template <class F>
		concept WaveGenerator = (std::is_invocable_r_v<double, F&, double>
			|| std::is_invocable_r_v<StereoSampleFloat32, F&, double>);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Wave
	//
	////////////////////////////////////////////////////////////////

	/// @brief ステレオの波形データとサンプリング周波数を所有します。
	/// @remark 左右各 1 サンプルの組を 1 フレームとし、位置や個数はフレーム単位で指定します。
	/// 例えば既定の 48,000 Hz では Wave{ 250ms } は 12,000 フレームの無音です。
	/// @remark 生成時のサンプリング周波数は MinSampleRate～MaxSampleRate の範囲に収めます。
	/// take()、drop()、slice() の結果は空でも元のサンプリング周波数を引き継ぎます。
	/// @remark ポインタ・イテレータ・span の取得は左辺値に限定され、元の要素の寿命と無効化規則に従います。
	/// @remark 右辺値の要素アクセスは値を返し、const 右辺値からの借用はできません。
	class Wave
	{
	public:

		/// @brief ステレオフレームを格納する配列型
		using container_type			= Array<StereoSampleFloat32>;

		/// @brief 配列の要素の型
		using value_type				= container_type::value_type;

		/// @brief 要素のポインタ型
		using pointer					= container_type::pointer;

		/// @brief 要素の const ポインタ型
		using const_pointer				= container_type::const_pointer;

		/// @brief 要素の参照型
		using reference					= container_type::reference;

		/// @brief 要素の const 参照型
		using const_reference			= container_type::const_reference;

		/// @brief イテレータ型
		using iterator					= container_type::iterator;

		/// @brief const イテレータ型
		using const_iterator			= container_type::const_iterator;

		/// @brief リバース・イテレータ型
		using reverse_iterator			= container_type::reverse_iterator;

		/// @brief const リバース・イテレータ型
		using const_reverse_iterator	= container_type::const_reverse_iterator;

		/// @brief 要素の個数を表現する型
		using size_type					= container_type::size_type;

		/// @brief 2 つの要素間の距離を表現する型
		using difference_type			= container_type::difference_type;

		/// @brief アロケータの型
		using allocator_type			= container_type::allocator_type;

		////////////////////////////////////////////////////////////////
		//
		//	MinSampleRate, DefaultSampleRate, MaxSampleRate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 最小のサンプリング周波数（Hz）
		static constexpr uint32 MinSampleRate		= 1'000;

		/// @brief 既定のサンプリング周波数（Hz）
		static constexpr uint32 DefaultSampleRate	= 48'000;

		/// @brief 最大のサンプリング周波数（Hz）
		static constexpr uint32 MaxSampleRate		= 384'000;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 既定のサンプリング周波数で空の波形を作成します。
		[[nodiscard]]
		Wave() = default;

		/// @brief コピーコンストラクタ
		/// @param other コピーする波形
		[[nodiscard]]
		Wave(const Wave& other) = default;

		/// @brief ムーブコンストラクタ
		/// @param other ムーブする波形
		[[nodiscard]]
		Wave(Wave&& other) = default;

		/// @brief サンプリング周波数を指定して空の波形を作成します。
		[[nodiscard]]
		explicit constexpr Wave(Arg::sampleRate_<uint32> sampleRate);

		/// @brief ステレオフレームの配列をコピーして波形を作成します。
		[[nodiscard]]
		constexpr Wave(const container_type& other, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief ステレオフレームの配列をムーブして波形を作成します。
		[[nodiscard]]
		constexpr Wave(container_type&& other, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief count フレームの無音を作成します。
		[[nodiscard]]
		explicit constexpr Wave(size_type count, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 指定した時間の無音を作成します。
		/// @anchor wave_duration
		/// @param duration 長さ。0 以下は空、正の長さは最も近いフレーム数に丸め、ちょうど半分は切り上げます。
		/// @param sampleRate サンプリング周波数（Hz）
		/// @throws std::length_error フレーム数が格納可能な上限を超える場合
		[[nodiscard]]
		explicit constexpr Wave(const Duration& duration, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 範囲 [first, last) の各要素からステレオフレームを作成します。
		template <std::input_iterator Iterator>
		[[nodiscard]]
		constexpr Wave(Iterator first, Iterator last, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief count フレームの波形を生成します。左右に同じ振幅を指定します。
		/// @see @ref wave_generate "波形の生成"
		[[nodiscard]]
		explicit constexpr Wave(size_type count, Arg::generator_<FunctionRef<double(double)>> generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 指定した時間の波形を生成します。左右に同じ振幅を指定します。
		/// @see @ref wave_generate "波形の生成"、@ref wave_duration "時間指定"
		[[nodiscard]]
		explicit constexpr Wave(const Duration& duration, Arg::generator_<FunctionRef<double(double)>> generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief count フレームの波形を生成します。左右の振幅を個別に指定します。
		/// @see @ref wave_generate "波形の生成"
		[[nodiscard]]
		explicit constexpr Wave(size_type count, Arg::generator_<FunctionRef<value_type(double)>> generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 指定した時間の波形を生成します。左右の振幅を個別に指定します。
		/// @see @ref wave_generate "波形の生成"、@ref wave_duration "時間指定"
		[[nodiscard]]
		explicit constexpr Wave(const Duration& duration, Arg::generator_<FunctionRef<value_type(double)>> generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief size フレーム分の領域を予約した空の波形を作成します。
		[[nodiscard]]
		explicit constexpr Wave(Arg::reserve_<size_type> size, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 音声ファイルを読み込みます。読み込めなければ空の波形になります。
		/// @remark 形式を省略すると自動判定します。未登録の形式を指定すると読み込みに失敗します。
		[[nodiscard]]
		explicit Wave(FilePathView path, AudioFormat format = AudioFormat::Unspecified);

		/// @brief リーダーの所有権を受け取って音声を読み込みます。読み込めなければ空の波形になります。
		/// @remark 形式を省略すると自動判定します。未登録の形式を指定すると読み込みに失敗します。
		[[nodiscard]]
		explicit Wave(std::unique_ptr<IReader> reader, AudioFormat format = AudioFormat::Unspecified);

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		Wave& operator =(const Wave&) = default;

		constexpr Wave& operator =(Wave&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したフレームを参照します。
		/// @throws std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr reference at(size_type index) &;

		/// @brief 指定したフレームを読み取り専用で参照します。
		/// @throws std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr const_reference at(size_type index) const&;

		/// @brief 一時波形から指定したフレームの値を取得します。
		/// @throws std::out_of_range index が範囲外の場合
		[[nodiscard]]
		constexpr value_type at(size_type index) &&;

		void at(size_type index) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief 要素にアクセスします。
		/// @pre index < size()
		/// @return 要素への参照
		[[nodiscard]]
		constexpr const value_type& operator [](size_type index) const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void operator [](size_type index) const&& = delete;

		/// @brief 要素にアクセスします。
		/// @pre index < size()
		/// @return 要素への参照
		[[nodiscard]]
		constexpr value_type& operator [](size_type index) & noexcept;

		/// @brief 要素にアクセスします。
		/// @pre index < size()
		/// @return 要素
		[[nodiscard]]
		constexpr value_type operator [](size_type index) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	front
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の要素への参照を返します。
		/// @return 先頭の要素への参照
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr reference front() & noexcept;

		/// @brief 先頭の要素への参照を返します。
		/// @return 先頭の要素への参照
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr const_reference front() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void front() const&& = delete;

		/// @brief 先頭の要素を返します。
		/// @return 先頭の要素
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr value_type front() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の要素への参照を返します。
		/// @return 末尾の要素への参照
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr reference back() & noexcept;

		/// @brief 末尾の要素への参照を返します。
		/// @return 末尾の要素への参照
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr const_reference back() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void back() const&& = delete;

		/// @brief 末尾の要素を返します。
		/// @return 末尾の要素
		/// @pre 波形が空でないこと
		[[nodiscard]]
		constexpr value_type back() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	data
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の要素を指すポインタを返します。
		/// @return 先頭の要素を指すポインタ
		[[nodiscard]]
		constexpr value_type* data() & noexcept;

		/// @brief 先頭の要素を指すポインタを返します。
		/// @return 先頭の要素を指すポインタ
		[[nodiscard]]
		constexpr const value_type* data() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void data() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		constexpr iterator begin() & noexcept;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		constexpr iterator end() & noexcept;

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator begin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void begin() const&& = delete;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator end() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void end() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の先頭位置を指すイテレータを返します。
		/// @return 配列の先頭位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator cbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cbegin() const&& = delete;

		/// @brief 配列の終端位置を指すイテレータを返します。
		/// @remark 有効な範囲は [begin, end) であるため、この位置に要素は存在しません
		/// @return 配列の終端位置を指すイテレータ
		[[nodiscard]]
		constexpr const_iterator cend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void cend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	rbegin, rend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr reverse_iterator rbegin() & noexcept;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr reverse_iterator rend() & noexcept;

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator rbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rbegin() const&& = delete;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator rend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void rend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	crbegin, crend
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾位置を指すリバース・イテレータを返します。
		/// @return 配列の末尾位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator crbegin() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crbegin() const&& = delete;

		/// @brief 配列の先端位置を指すリバース・イテレータを返します。
		/// @remark 有効な範囲は [rbegin, rend) であるため、この位置に要素は存在しません
		/// @return 配列の先端位置を指すリバース・イテレータ
		[[nodiscard]]
		constexpr const_reverse_iterator crend() const& noexcept;

		/// @brief const 右辺値からの借用を禁止します。
		void crend() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	empty, isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief フレームが 1 つもなければ true を返します。
		[[nodiscard]]
		constexpr bool empty() const noexcept;

		/// @brief empty() と同じ結果を返します。
		[[nodiscard]]
		constexpr bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indexInBounds
		//
		////////////////////////////////////////////////////////////////

		/// @brief index が波形内のフレームを指していれば true を返します。
		[[nodiscard]]
		constexpr bool indexInBounds(size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形が空でなければ true を返します。
		[[nodiscard]]
		constexpr explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	samples
		//
		////////////////////////////////////////////////////////////////

		/// @brief size() と同じフレーム数を返します。
		[[nodiscard]]
		constexpr size_t samples() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ssamples
		//
		////////////////////////////////////////////////////////////////

		/// @brief ssize() と同じ符号付きのフレーム数を返します。
		[[nodiscard]]
		constexpr isize ssamples() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形のフレーム数を返します。
		[[nodiscard]]
		constexpr size_t size() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	ssize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形のフレーム数を符号付き整数で返します。
		[[nodiscard]]
		constexpr isize ssize() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	size_bytes
		//
		////////////////////////////////////////////////////////////////

		/// @brief 全フレームのデータ量（バイト）を返します。
		[[nodiscard]]
		constexpr size_t size_bytes() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	duration
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形の長さ（フレーム数をサンプリング周波数で割った時間）を返します。
		[[nodiscard]]
		constexpr Duration duration() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	sampleRate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 1 秒あたりのフレーム数（Hz）を返します。
		[[nodiscard]]
		constexpr uint32 sampleRate() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	setSampleRate
		//
		////////////////////////////////////////////////////////////////

		/// @brief フレームの値と個数を保ち、サンプリング周波数だけを変更します。
		/// @param sampleRate 新しいサンプリング周波数（Hz）。MinSampleRate～MaxSampleRate の範囲に収めます。
		/// @remark 例えば 24,000 Hz から 48,000 Hz に変更すると、再生時間が半分になり、音が 1 オクターブ上がります。
		/// 音の高さと長さを保つには WaveProcessing::Resample() を使います。
		constexpr void setSampleRate(uint32 sampleRate) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	reserve
		//
		////////////////////////////////////////////////////////////////

		/// @brief フレーム数を変えずに、少なくとも n フレームを格納できる領域を確保します。
		constexpr void reserve(size_type n);

		////////////////////////////////////////////////////////////////
		//
		//	capacity
		//
		////////////////////////////////////////////////////////////////

		/// @brief 再確保せずに格納できるフレーム数を返します。
		[[nodiscard]]
		constexpr size_type capacity() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	shrink_to_fit
		//
		////////////////////////////////////////////////////////////////

		/// @brief 未使用の領域の解放を要求します。容量が減るとは限りません。
		constexpr void shrink_to_fit();

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 容量とサンプリング周波数を維持して波形を空にします。
		constexpr void clear() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	release
		//
		////////////////////////////////////////////////////////////////

		/// @brief サンプリング周波数を維持して波形を空にし、確保した領域を解放します。
		constexpr void release();

		////////////////////////////////////////////////////////////////
		//
		//	push_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾に 1 フレームを追加します。
		constexpr void push_back(value_type sample);

		////////////////////////////////////////////////////////////////
		//
		//	emplace_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した引数から末尾に 1 フレームを構築し、その参照を返します。
		template <class... Args>
		constexpr reference emplace_back(Args&&... args) &;

		////////////////////////////////////////////////////////////////
		//
		//	pop_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾の 1 フレームを取り除きます。
		/// @pre 波形が空でないこと
		constexpr void pop_back();

		////////////////////////////////////////////////////////////////
		//
		//	resize
		//
		////////////////////////////////////////////////////////////////

		/// @brief count フレームに変更し、増えた部分を無音にします。
		constexpr void resize(size_type count);

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形データとサンプリング周波数を入れ替えます。
		constexpr void swap(Wave& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	append
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じサンプリング周波数の波形を末尾に連結します。
		/// @anchor wave_append
		/// @param other 連結する波形
		/// @remark `wave.append(wave)` では同じ波形を 2 回繰り返します。`wave.append(std::move(wave))` では連結しません。
		/// @return *this
		/// @throws Error サンプリング周波数が異なる場合。どちらの波形も変更しません。
		constexpr Wave& append(const Wave& other) &;

		/// @brief 波形を末尾に連結します。
		/// @see @ref wave_append "波形の連結"
		constexpr Wave& append(Wave&& other) &;

		/// @brief 一時波形の末尾に連結し、結果を返します。
		/// @see @ref wave_append "波形の連結"
		[[nodiscard]]
		constexpr Wave append(const Wave& other) &&;

		/// @brief 一時波形の末尾に連結し、結果を返します。
		/// @see @ref wave_append "波形の連結"
		[[nodiscard]]
		constexpr Wave append(Wave&& other) &&;

		////////////////////////////////////////////////////////////////
		//
		//	subspan
		//
		////////////////////////////////////////////////////////////////

		/// @brief pos から count フレーム（省略時は末尾まで）をコピーせずに参照します。
		/// @pre pos <= size() で、指定した範囲全体が波形内にあること
		[[nodiscard]]
		constexpr std::span<value_type> subspan(size_type pos, size_type count = std::dynamic_extent) & noexcept SIV3D_LIFETIMEBOUND;

		/// @brief pos から count フレーム（省略時は末尾まで）を読み取り専用で参照します。
		/// @pre pos <= size() で、指定した範囲全体が波形内にあること
		[[nodiscard]]
		constexpr std::span<const value_type> subspan(size_type pos, size_type count = std::dynamic_extent) const& noexcept SIV3D_LIFETIMEBOUND;

		void subspan(size_type pos, size_type count = std::dynamic_extent) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	fillZero
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形の長さを変えずに無音にします。
		/// @return *this
		constexpr Wave& fillZero() & noexcept;

		/// @brief 波形の長さを変えずに無音にします。一時波形の記憶領域を再利用して結果を返します。
		[[nodiscard]]
		constexpr Wave fillZero() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した形式で音声を保存します。
		/// @param path 保存先のファイルパス
		/// @param format 保存形式。省略すると拡張子から判定します。
		/// @remark 形式を省略すると .m4a には M4A、.aac には ADTS で保存します。AudioFormat::AAC を明示すると常に ADTS です。
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool save(FilePathView path, AudioFormat format = AudioFormat::Unspecified) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveWAV
		//
		////////////////////////////////////////////////////////////////

		/// @brief WAV 形式で保存します。
		/// @param path 保存先のファイルパス
		/// @param format サンプル形式とチャンネル数
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool saveWAV(FilePathView path, WAVSaveFormat format = WAVSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveAIFF
		//
		////////////////////////////////////////////////////////////////

		/// @brief AIFF 形式で保存します。失敗時は既存のファイルを保持します。
		/// @param path 保存先のファイルパス（`U"output/sound.aiff"` など）
		/// @param format 整数 PCM のビット深度とチャンネル数
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool saveAIFF(FilePathView path, AIFFSaveFormat format = AIFFSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveFLAC
		//
		////////////////////////////////////////////////////////////////

		/// @brief FLAC 形式で保存します。
		/// @param path 保存先のファイルパス
		/// @param format 整数 PCM のビット深度とチャンネル数
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool saveFLAC(FilePathView path, FLACSaveFormat format = FLACSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveOggVorbis
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg Vorbis 形式（ステレオ、200,000 Hz 以下）で保存します。
		/// @param path 保存先のファイルパス
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool saveOggVorbis(FilePathView path, OggVorbisQuality quality = OggVorbisQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveOpus
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg Opus 形式（ステレオ、48,000 Hz）で保存します。
		/// @param path 保存先のファイルパス
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool saveOpus(FilePathView path, OpusQuality quality = OpusQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveAAC
		//
		////////////////////////////////////////////////////////////////

		/// @brief AAC（ADTS）形式で保存します。失敗時は既存のファイルを保持します。
		/// @param path 保存先のファイルパス（`U"output/sound.aac"` など）
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @see AACEncoder
		bool saveAAC(FilePathView path, AACQuality quality = AACQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveM4A
		//
		////////////////////////////////////////////////////////////////

		/// @brief M4A（AAC-LC）形式で保存します。失敗時は既存のファイルを保持します。
		/// @param path 保存先のファイルパス（`U"output/sound.m4a"` など）
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @see M4AEncoder
		bool saveM4A(FilePathView path, AACQuality quality = AACQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveMP3
		//
		////////////////////////////////////////////////////////////////

	# if SIV3D_PLATFORM(WINDOWS)

		/// @brief MP3 形式で保存します。失敗時は既存のファイルを保持します。
		/// @param path 保存先のファイルパス（`U"output/sound.mp3"` など）
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @see MP3Encoder
		bool saveMP3(FilePathView path, MP3Quality quality = MP3Quality::High) const;

	# endif

		////////////////////////////////////////////////////////////////
		//
		//	drop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の Min(n, size()) 個を除いた列を返します。
		/// @remark 個数と位置の単位はステレオフレームです。サンプルレートを引き継ぎ、右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		constexpr Wave drop(size_type n) const&;

		/// @brief 先頭の Min(n, size()) 個を除いた列を返します。
		/// @remark 元の記憶領域を再利用します。
		/// @remark サンプルレートを引き継ぎます。位置と個数の単位はステレオフレームです。
		[[nodiscard]]
		constexpr Wave drop(size_type n) &&;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定形式でエンコードします。
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(AudioFormat format) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeWAV
		//
		////////////////////////////////////////////////////////////////

		/// @brief WAV 形式でエンコードします。
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeWAV(WAVSaveFormat format = WAVSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeAIFF
		//
		////////////////////////////////////////////////////////////////

		/// @brief AIFF 形式でエンコードします。
		/// @param format 整数 PCM のビット深度とチャンネル数
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeAIFF(AIFFSaveFormat format = AIFFSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeFLAC
		//
		////////////////////////////////////////////////////////////////

		/// @brief FLAC 形式でエンコードします。
		/// @param format 整数 PCM のビット深度とチャンネル数
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeFLAC(FLACSaveFormat format = FLACSaveFormat::Default) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeOggVorbis
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg Vorbis 形式（ステレオ、200,000 Hz 以下）でエンコードします。
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeOggVorbis(OggVorbisQuality quality = OggVorbisQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeOpus
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg Opus 形式（ステレオ、48,000 Hz）でエンコードします。
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeOpus(OpusQuality quality = OpusQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeAAC
		//
		////////////////////////////////////////////////////////////////

		/// @brief AAC（ADTS）形式でエンコードします。
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		/// @see AACEncoder
		[[nodiscard]]
		Blob encodeAAC(AACQuality quality = AACQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeM4A
		//
		////////////////////////////////////////////////////////////////

		/// @brief M4A（AAC-LC）形式でエンコードします。
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		/// @see M4AEncoder
		[[nodiscard]]
		Blob encodeM4A(AACQuality quality = AACQuality::High) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeMP3
		//
		////////////////////////////////////////////////////////////////

	# if SIV3D_PLATFORM(WINDOWS)

		/// @brief MP3 形式でエンコードします。
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		/// @see MP3Encoder
		[[nodiscard]]
		Blob encodeMP3(MP3Quality quality = MP3Quality::High) const;

	# endif

		////////////////////////////////////////////////////////////////
		//
		//	fill
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべてのフレームに sample を設定します。
		/// @return *this
		constexpr Wave& fill(value_type sample) & noexcept;

		/// @brief すべてのフレームに sample を設定します。一時波形の記憶領域を再利用して結果を返します。
		[[nodiscard]]
		constexpr Wave fill(value_type sample) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	get_if
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定位置のステレオフレームへのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		constexpr value_type* get_if(size_type index) & noexcept;

		/// @brief 指定位置の要素へのポインタを返します。範囲外では nullptr を返します。
		[[nodiscard]]
		constexpr const value_type* get_if(size_type index) const& noexcept;

		void get_if(size_type) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	head_span
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭から最大 n フレームをコピーせずに参照します。
		[[nodiscard]]
		constexpr std::span<value_type> head_span(size_type n) & noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 先頭から最大 n フレームを読み取り専用で参照します。
		[[nodiscard]]
		constexpr std::span<const value_type> head_span(size_type n) const& noexcept SIV3D_LIFETIMEBOUND;

		void head_span(size_type n) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	reverse, reversed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の組を保ってフレームを逆順に並べ替えます。
		/// @return *this
		constexpr Wave& reverse() & noexcept;

		/// @brief 左右の組を保ってフレームを逆順に並べ替えます。一時波形の記憶領域を再利用して結果を返します。
		[[nodiscard]]
		constexpr Wave reverse() && noexcept;

		/// @brief フレームを逆順に並べた波形を返します。
		[[nodiscard]]
		constexpr Wave reversed() const&;

		/// @brief 一時波形の記憶領域を再利用して逆順の波形を返します。
		[[nodiscard]]
		constexpr Wave reversed() && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	slice
		//
		////////////////////////////////////////////////////////////////

		/// @brief index から末尾までを返します。範囲外の位置では std::out_of_range を送出します。
		/// @remark 個数と位置の単位はステレオフレームです。サンプルレートを引き継ぎ、右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		constexpr Wave slice(size_type index) const&;

		/// @brief 指定した範囲を返します。不正な範囲では std::out_of_range を送出します。
		/// @remark 元の記憶領域を再利用します。
		/// @remark サンプルレートを引き継ぎます。位置と個数の単位はステレオフレームです。
		[[nodiscard]]
		constexpr Wave slice(size_type index) &&;

		/// @brief 指定した範囲を返します。不正な範囲では std::out_of_range を送出します。
		/// @remark 個数と位置の単位はステレオフレームです。サンプルレートを引き継ぎ、右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		constexpr Wave slice(size_type index, size_type length) const&;

		/// @brief 指定した範囲を返します。不正な範囲では std::out_of_range を送出します。
		/// @remark 元の記憶領域を再利用します。
		/// @remark サンプルレートを引き継ぎます。位置と個数の単位はステレオフレームです。
		[[nodiscard]]
		constexpr Wave slice(size_type index, size_type length) &&;

		////////////////////////////////////////////////////////////////
		//
		//	tail_span
		//
		////////////////////////////////////////////////////////////////

		/// @brief 末尾から最大 n フレームをコピーせずに参照します。
		[[nodiscard]]
		constexpr std::span<value_type> tail_span(size_type n) & noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 末尾から最大 n フレームを読み取り専用で参照します。
		[[nodiscard]]
		constexpr std::span<const value_type> tail_span(size_type n) const& noexcept SIV3D_LIFETIMEBOUND;

		void tail_span(size_type n) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	take
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭の Min(n, size()) 個を返します。
		/// @remark 個数と位置の単位はステレオフレームです。サンプルレートを引き継ぎ、右辺値では元の記憶領域を再利用します。
		[[nodiscard]]
		constexpr Wave take(size_type n) const&;

		/// @brief 先頭の Min(n, size()) 個を返します。
		/// @remark 元の記憶領域を再利用します。
		/// @remark サンプルレートを引き継ぎます。位置と個数の単位はステレオフレームです。
		[[nodiscard]]
		constexpr Wave take(size_type n) &&;

		////////////////////////////////////////////////////////////////
		//
		//	sampleIndex, timeAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定時刻に最も近いフレーム境界を [0, size()] の範囲で返します。
		/// @remark ちょうど中間のときは後の境界を選びます。終端では size() を返します。
		[[nodiscard]]
		constexpr size_type sampleIndex(Duration time) const noexcept;

		/// @brief フレーム境界の時刻を返します。終端以降は duration() を返します。
		[[nodiscard]]
		constexpr Duration timeAt(size_type index) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	subview, subviewByTime
		//
		////////////////////////////////////////////////////////////////

		/// @brief pos から最大 count フレームをコピーせずに参照します。終端以降は空になります。
		/// @remark 一時的な参照には subview()、元の波形と独立に保持するには slice() を使います。
		[[nodiscard]]
		WaveView subview(size_type pos = 0, size_type count = std::dynamic_extent) const& noexcept SIV3D_LIFETIMEBOUND;

		WaveView subview(size_type = 0, size_type = std::dynamic_extent) const&& = delete;

		/// @brief 時間で指定した区間をコピーせずに参照します。
		/// @see @ref wave_time_interval "時間で指定する範囲"
		[[nodiscard]]
		WaveView subviewByTime(Duration start, Duration length) const& noexcept SIV3D_LIFETIMEBOUND;

		WaveView subviewByTime(Duration, Duration) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	sliceByTime, take, drop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形と指定時間の区間が重なる部分を切り出します。
		/// @see @ref wave_time_interval "時間で指定する範囲"
		[[nodiscard]]
		Wave sliceByTime(Duration start, Duration length) const&;

		/// @brief 一時波形から時間で指定した部分を切り出します。
		[[nodiscard]]
		Wave sliceByTime(Duration start, Duration length) &&;

		/// @brief 先頭から指定時刻のフレーム境界までの波形を返します。
		/// @see sampleIndex()
		[[nodiscard]]
		constexpr Wave take(Duration time) const&;

		/// @brief 一時波形の先頭から指定時刻までを取り出します。
		[[nodiscard]]
		constexpr Wave take(Duration time) &&;

		/// @brief 指定時刻のフレーム境界から終端までの波形を返します。
		/// @see sampleIndex()
		[[nodiscard]]
		constexpr Wave drop(Duration time) const&;

		/// @brief 一時波形から指定時刻以降を取り出します。
		[[nodiscard]]
		constexpr Wave drop(Duration time) &&;

		////////////////////////////////////////////////////////////////
		//
		//	assign, append, asArray
		//
		////////////////////////////////////////////////////////////////

		/// @brief 区間をサンプリング周波数ごとコピーします。自分自身の一部も指定できます。
		/// @remark 確保済みの記憶領域を再利用します。
		Wave& assign(WaveView src) &;

		/// @brief 一時波形の内容を置き換えた結果を返します。
		[[nodiscard]]
		Wave assign(WaveView src) &&;

		/// @brief 波形の一部を連結します。例えば wave.append(wave.subview(0, 100)) で先頭の最大 100 フレームを末尾に追加します。
		/// @see @ref wave_append "波形の連結"
		Wave& append(WaveView src) &;

		/// @brief 区間を一時波形に連結した結果を返します。
		/// @see @ref wave_append "波形の連結"
		[[nodiscard]]
		Wave append(WaveView src) &&;

		/// @brief フレーム配列を参照します。配列にサンプリング周波数は含まれません。
		[[nodiscard]]
		constexpr const container_type& asArray() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時波形からフレーム配列を取り出します。
		[[nodiscard]]
		constexpr container_type asArray() && noexcept;

		void asArray() const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	applyGain, swapChannels, fadeIn, fadeOut, removeSilenceFromStart, removeSilenceFromEnd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右の振幅に gain を掛けます。結果は [-1, 1] に制限しません。
		Wave& applyGain(float gain) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see applyGain(float)
		[[nodiscard]]
		Wave applyGain(float gain) && noexcept;

		/// @brief 波形全体の左右を入れ替えます。
		Wave& swapChannels() & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see swapChannels()
		[[nodiscard]]
		Wave swapChannels() && noexcept;

		/// @brief 先頭の最大 count フレームに線形のフェードインを適用します。
		/// @anchor wave_fade
		/// @remark フェードする部分の外側の端を無音、内側の端を元の振幅にします。0 フレームなら変更せず、1 フレームなら無音にします。
		/// 重なる区間には呼び出した順に倍率が掛かります。
		Wave& fadeIn(size_type count) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see fadeIn(size_type)
		[[nodiscard]]
		Wave fadeIn(size_type count) && noexcept;

		/// @brief 時間指定でフェードインします。長さは sampleIndex() でフレーム数に変換します。
		/// @see @ref wave_fade "フェードの境界"
		Wave& fadeIn(Duration length) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see fadeIn(Duration)
		[[nodiscard]]
		Wave fadeIn(Duration length) && noexcept;

		/// @brief 末尾の最大 count フレームに線形のフェードアウトを適用します。
		/// @see @ref wave_fade "フェードの境界"
		Wave& fadeOut(size_type count) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see fadeOut(size_type)
		[[nodiscard]]
		Wave fadeOut(size_type count) && noexcept;

		/// @brief 時間指定でフェードアウトします。長さは sampleIndex() でフレーム数に変換します。
		/// @see @ref wave_fade "フェードの境界"
		Wave& fadeOut(Duration length) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see fadeOut(Duration)
		[[nodiscard]]
		Wave fadeOut(Duration length) && noexcept;

		/// @brief 左右とも振幅の絶対値が threshold 以下のフレームを先頭から除去します。負のしきい値は 0 とします。
		Wave& removeSilenceFromStart(double threshold = 0.0) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see removeSilenceFromStart(double)
		[[nodiscard]]
		Wave removeSilenceFromStart(double threshold = 0.0) && noexcept;

		/// @brief 左右とも振幅の絶対値が threshold 以下のフレームを末尾から除去します。負のしきい値は 0 とします。
		Wave& removeSilenceFromEnd(double threshold = 0.0) & noexcept;

		/// @brief 一時波形を加工した結果を返します。
		/// @see removeSilenceFromEnd(double)
		[[nodiscard]]
		Wave removeSilenceFromEnd(double threshold = 0.0) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Generate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 時刻から振幅を生成して波形を作成します。
		/// @anchor wave_generate
		/// @param count フレーム数
		/// @param generator 先頭から順に、各フレームの時刻（秒）を double で受け取る関数。
		/// 数値を返すと左右に同じ値を、StereoSampleFloat32 を返すと左右にそれぞれの値を格納します。
		/// @param sampleRate サンプリング周波数（Hz）
		/// @return フレーム i の時刻を i / サンプリング周波数として生成した波形。振幅は制限しません。
		/// @remark 例は Wave::Generate(12000, [](double t) { return 0.2 * Periodic::Sine1_1(440_Hz, t); }) です。
		template <detail::WaveGenerator F>
		[[nodiscard]]
		static constexpr Wave Generate(size_type count, F&& generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		/// @brief 指定した時間の波形を生成します。
		/// @see @ref wave_generate "波形の生成"、@ref wave_duration "時間指定"
		template <detail::WaveGenerator F>
		[[nodiscard]]
		static constexpr Wave Generate(const Duration& duration, F&& generator, Arg::sampleRate_<uint32> sampleRate = DefaultSampleRate);

		////////////////////////////////////////////////////////////////
		//
		//	Note
		//
		////////////////////////////////////////////////////////////////

		/// @brief 標準音源 GMGSx で楽器の単音を作成します。離鍵後の余韻は最長 500 ms です。
		/// @param instrument 楽器
		/// @param key MIDI 鍵番号（0～127）。例えば MIDIKey::C4 は中央のドです。
		/// @param noteOn 押鍵から離鍵までの時間。48,000 Hz で丸めて 1 フレーム以上必要です。
		/// @param velocity 打鍵の強さ（1～127）
		/// @return 前後の完全な無音を除いた 48,000 Hz の波形。標準音源の未同梱、引数不正、合成失敗、全体が無音の場合は空の波形
		/// @remark 余韻が上限に達しても発音中の場合だけ、離鍵から上限まで線形にフェードアウトします。
		/// @remark 呼び出すたびに音源を展開します。同じ音を何度も鳴らすには SoundEffect を作って使い回してください。
		/// 多数の音を合成するときは SoundFont::LoadDefault() で音源を一度だけ読み込み、SoundFont::renderNote() で余韻や無音を含む波形を取得できます。
		/// @code
		/// const SoundEffect coin{ Wave::Note(GMInstrument::Marimba, MIDIKey::C5, 100ms) };
		/// @endcode
		[[nodiscard]]
		static Wave Note(GMInstrument instrument, int32 key, Duration noteOn, int32 velocity = 100);

		/// @brief 離鍵後の余韻の上限を指定して楽器の単音を作成します。
		/// @param instrument 楽器
		/// @param key MIDI 鍵番号（0～127）
		/// @param noteOn 押鍵から離鍵までの時間
		/// @param tailLimit 余韻の上限（0 以上）。0ms では離鍵時にフェードせず終了します。
		/// @param velocity 打鍵の強さ（1～127）
		/// @return 前後の完全な無音を除いた波形。合成できない場合は空の波形
		/// @see Note(GMInstrument, int32, Duration, int32)
		[[nodiscard]]
		static Wave Note(GMInstrument instrument, int32 key, Duration noteOn, Duration tailLimit, int32 velocity = 100);

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief サンプリング周波数とすべてのフレームが等しければ true を返します。
		[[nodiscard]]
		friend constexpr bool operator ==(const Wave& lhs, const Wave& rhs) noexcept
		{
			return ((lhs.m_sampleRate == rhs.m_sampleRate) && (lhs.m_container == rhs.m_container));
		}

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの波形を入れ替えます。
		/// @param lhs 一方の波形
		/// @param rhs もう一方の波形
		friend constexpr void swap(Wave& lhs, Wave& rhs) noexcept
		{
			lhs.swap(rhs);
		}


	private:

		friend class WaveView;

		container_type m_container;

		uint32 m_sampleRate = DefaultSampleRate;
	};
}

# include "detail/Wave.ipp"
