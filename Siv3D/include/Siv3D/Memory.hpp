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
# include <cstddef>
# include <cstdint>
# include <cstdlib>
# include <new>
# include <type_traits>
# include <utility>
# include "Platform.hpp"
# if SIV3D_USE_MIMALLOC
#	include <ThirdParty/mimalloc/mimalloc.h>
# endif

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PointerSize
	//
	////////////////////////////////////////////////////////////////

	/// @brief ポインタのサイズ
	inline constexpr size_t PointerSize{ sizeof(void*) };

	////////////////////////////////////////////////////////////////
	//
	//	MinAlignment
	//
	////////////////////////////////////////////////////////////////

	/// @brief 最小のメモリアラインメント
	inline constexpr size_t MinAlignment{ __STDCPP_DEFAULT_NEW_ALIGNMENT__ };

	////////////////////////////////////////////////////////////////
	//
	//	Malloc
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリを確保します。
	/// @param size バイト数
	/// @return 確保したメモリ。失敗時は nullptr
	[[nodiscard]]
	SIV3D_RESTRICT
	void* Malloc(size_t size) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Calloc
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリを確保し、すべてのバイトを 0 にします。
	/// @param count 要素数
	/// @param size 1 要素のバイト数
	/// @return 確保したメモリ。失敗時は nullptr
	[[nodiscard]]
	SIV3D_RESTRICT
	void* Calloc(size_t count, size_t size) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Realloc
	//
	////////////////////////////////////////////////////////////////

	/// @brief メモリのサイズを変更し、新旧のサイズの小さい方まで内容を保持します。
	/// @param p 確保済みのメモリ。nullptr の場合は新規に確保します。
	/// @param newSize 新しいバイト数
	/// @return 変更後のメモリ。正のサイズの確保に失敗した場合は nullptr を返し、元のメモリを保持します。
	[[nodiscard]]
	void* Realloc(void* p, size_t newSize) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	Free
	//
	////////////////////////////////////////////////////////////////

	/// @brief `Malloc()`, `Calloc()`, `Realloc()` で確保したメモリを解放します。
	/// @param p 解放するメモリのポインタ
	void Free(void* p) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	AlignedMalloc
	//
	////////////////////////////////////////////////////////////////

	/// @brief アライメントを指定してメモリを確保します。
	/// @param size 確保するメモリのサイズ（バイト）
	/// @param alignment 2 のべき乗で指定するアライメント（バイト）
	/// @return 確保したメモリ。確保に失敗した場合 nullptr
	[[nodiscard]]
	SIV3D_RESTRICT
	void* AlignedMalloc(size_t size, size_t alignment) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	AlignedFree
	//
	////////////////////////////////////////////////////////////////

	/// @brief `AlignedMalloc()` で確保したメモリを解放します。
	/// @param p 解放するメモリのポインタ
	/// @param alignment 確保時に指定したアライメント（バイト）
	void AlignedFree(void* p, size_t alignment) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	AlignedNew
	//
	////////////////////////////////////////////////////////////////

	/// @brief アライメントを考慮して、指定した型のためのメモリ領域を確保し、オブジェクトを構築します。
	/// @tparam Type 構築するオブジェクト
	/// @tparam Args コンストラクタ引数の型
	/// @param args コンストラクタ引数
	/// @remark 確保したポインタは `AlignedDelete()` で解放する必要があります。
	/// @return 構築したオブジェクトへのポインタ
	/// @throws std::bad_alloc メモリの確保に失敗した場合
	/// @remark 構築時の例外はメモリを解放してから再送出します。
	template <class Type, class ...Args>
		requires std::is_constructible_v<Type, Args...>
	[[nodiscard]]
	Type* AlignedNew(Args&&... args);

	////////////////////////////////////////////////////////////////
	//
	//	AlignedDelete
	//
	////////////////////////////////////////////////////////////////

	/// @brief `AlignedNew()` で確保したオブジェクトを破棄し、メモリ領域を解放します。
	/// @tparam Type オブジェクトの型
	/// @param p 解放するメモリ領域の先頭ポインタ
	/// @param alignment 確保時のアライメント `alignof(Type)`
	/// @remark p が nullptr の場合は何も起こりません。
	template <class Type>
	void AlignedDelete(Type* p, size_t alignment);

	////////////////////////////////////////////////////////////////
	//
	//	IsAligned
	//
	////////////////////////////////////////////////////////////////

	/// @brief ポインタが指定したサイズにアライメントされているかを返します。
	/// @param p アライメントを調べるポインタ
	/// @param alignment 0 より大きいアライメント（バイト）
	/// @return 指定したサイズにアライメントされている場合 true, それ以外の場合は false
	[[nodiscard]]
	bool IsAligned(const void* p, size_t alignment) noexcept;

	////////////////////////////////////////////////////////////////
	//
	//	GetAlignment
	//
	////////////////////////////////////////////////////////////////

	/// @brief ポインタのアライメントを返します。
	/// @param p アライメントを調べるポインタ
	/// @return アドレスを割り切る最大の 2 のべき乗。nullptr の場合は 0
	[[nodiscard]]
	size_t GetAlignment(const void* p) noexcept;
}

# include "detail/Memory.ipp"
