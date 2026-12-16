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
# include "Array.hpp"
# include "INIItem.hpp"
# include "INIWriteOptions.hpp"
# include "HashMap.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	INISection
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI ファイルの 1 つのセクションを表す構造体
	/// @remark セクション内の値は INIItem として文字列で保持されます。
	/// @remark items を直接走査した場合、プロパティの順序は保証されません。ファイル上または追加順の順序で取得するには propertyView() を使います。
	struct INISection
	{
		/// @brief プロパティ用 HashMap のイテレータ型
		using iterator = HashMap<String, INIItem>::iterator;

		/// @brief プロパティ用 HashMap の const イテレータ型
		using const_iterator = HashMap<String, INIItem>::const_iterator;

		/// @brief セクション内のプロパティ
		struct Property
		{
			/// @brief キー
			String key;

			/// @brief 値
			String value;

			/// @brief セクション内でのインデックス（小さいほど上位）
			int32 index = 0;
		};

		/// @brief セクション名
		/// @remark 空文字列はグローバル（無名）セクションを表します。
		String name;

		/// @brief プロパティ
		/// @remark 直接走査した場合、順序は保証されません。ファイル上の順序で取得するには propertyView() を使います。
		/// @remark 直接変更すると、プロパティの順序情報が壊れる可能性があります。通常は addProperty() / removeProperty() を使います。
		HashMap<String, INIItem> items;

		////////////////////////////////////////////////////////////////
		//
		//	hasProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したプロパティが存在するかを返します。
		/// @param key プロパティのキー
		/// @return プロパティが存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasProperty(StringView key) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	addProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティを追加または更新します。
		/// @param key プロパティのキー
		/// @param value プロパティの値
		/// @remark value は Format() により文字列化されます。
		/// @remark 既に同じキーが存在する場合、値を更新します。
		void addProperty(StringView key, const Concept::Formattable auto& value);

		////////////////////////////////////////////////////////////////
		//
		//	removeProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティを削除します。
		/// @param key 削除するプロパティのキー
		/// @remark 指定したプロパティが存在しない場合は何もしません。
		void removeProperty(StringView key);

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティへの参照を返します。
		/// @param key プロパティのキー
		/// @return プロパティへの参照
		/// @throw Error 指定したプロパティが存在しない場合
		[[nodiscard]]
		const INIItem& operator [](StringView key) const;

		/// @brief プロパティへの参照を返します。
		/// @param key プロパティのキー
		/// @return プロパティへの参照
		/// @throw Error 指定したプロパティが存在しない場合
		[[nodiscard]]
		INIItem& operator [](StringView key);

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティの走査開始位置を返します。
		/// @return プロパティの先頭を指すイテレータ
		/// @remark 走査順序はファイル上の順序とは限りません。順序付きで取得するには propertyView() を使います。
		[[nodiscard]]
		iterator begin() noexcept;

		/// @brief プロパティの走査終了位置を返します。
		/// @return プロパティの終端を指すイテレータ
		[[nodiscard]]
		iterator end() noexcept;

		/// @brief プロパティの走査開始位置を返します。
		/// @return プロパティの先頭を指す const イテレータ
		/// @remark 走査順序はファイル上の順序とは限りません。順序付きで取得するには propertyView() を使います。
		[[nodiscard]]
		const_iterator begin() const noexcept;

		/// @brief プロパティの走査終了位置を返します。
		/// @return プロパティの終端を指す const イテレータ
		[[nodiscard]]
		const_iterator end() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティの走査開始位置を返します。
		/// @return プロパティの先頭を指す const イテレータ
		/// @remark 走査順序はファイル上の順序とは限りません。順序付きで取得するには propertyView() を使います。
		[[nodiscard]]
		const_iterator cbegin() const noexcept;

		/// @brief プロパティの走査終了位置を返します。
		/// @return プロパティの終端を指す const イテレータ
		[[nodiscard]]
		const_iterator cend() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	get
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param key プロパティのキー
		/// @return 変換された値
		/// @throw Error プロパティが存在しない場合、または値の変換に失敗した場合
		template <class Type>
		[[nodiscard]]
		Type get(StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	getOr
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティ値を指定した型に変換して返します。失敗した場合はデフォルト値を返します。
		/// @tparam Type 取得する型
		/// @tparam U デフォルト値の型
		/// @param key プロパティのキー
		/// @param defaultValue デフォルト値
		/// @return 変換された値。プロパティが存在しない場合、または値の変換に失敗した場合は defaultValue
		template <class Type, class U>
		[[nodiscard]]
		Type getOr(StringView key, U&& defaultValue) const;

		////////////////////////////////////////////////////////////////
		//
		//	getOpt
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param key プロパティのキー
		/// @return 変換に成功した場合はその値、失敗した場合は none
		/// @remark プロパティが存在しない場合も none を返します。
		template <class Type>
		[[nodiscard]]
		Optional<Type> getOpt(StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	propertyView
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクション内のプロパティを追加順に返します。
		/// @return プロパティの一覧
		/// @remark 返される配列はコピーです。
		[[nodiscard]]
		Array<Property> propertyView() const;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションを INI 形式の文字列に変換します。
		/// @param options 書き出しオプション
		/// @return INI 形式の文字列
		/// @remark セクション名が空の場合、セクションヘッダは出力されません。
		[[nodiscard]]
		String format(const INIWriteOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	_addProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief プロパティを内部表現に追加します。
		/// @param key プロパティのキー
		/// @param value プロパティの値
		/// @remark 内部実装用です。ユーザコードでは通常 addProperty() を使います。
		void _addProperty(StringView key, String&& value);
	};
}

# include "detail/INISection.ipp"
