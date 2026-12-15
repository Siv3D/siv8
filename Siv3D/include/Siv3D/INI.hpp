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
# include "Common.hpp"
# include "String.hpp"
# include "Array.hpp"
# include "Optional.hpp"
# include "Result.hpp"
# include "IReader.hpp"
# include "HashMap.hpp"
# include "Format.hpp"
# include "INIItem.hpp"
# include "INISection.hpp"
# include "INIParseErrorReason.hpp"
# include "INIReadOptions.hpp"
# include "INIWriteOptions.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	INI
	//
	////////////////////////////////////////////////////////////////

	/// @brief INI 形式のデータを保持し、読み込み・編集・書き出しを行うクラス
	/// @remark INI の値は文字列として保持され、get() / getOpt() / getOr() で指定した型に変換して取得できます。
	/// @remark 空の INI データは有効です。読み込みやパースに失敗した場合は Invalid() による無効な INI データになります。
	class INI
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 有効な空の INI データを作成します。
		[[nodiscard]]
		INI() = default;

		/// @brief INI 形式のデータをファイルからロードして作成します。
		/// @param path ファイルパス
		/// @param options 読み込みオプション
		/// @remark ロードに失敗した場合、無効な INI データになります。詳細なエラー情報が必要な場合は LoadResult() を使います。
		[[nodiscard]]
		explicit INI(FilePathView path, const INIReadOptions& options = {});

		/// @brief Reader から INI 形式のデータをロードして作成します。
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @remark ロードに失敗した場合、無効な INI データになります。詳細なエラー情報が必要な場合は LoadResult() を使います。
		[[nodiscard]]
		explicit INI(std::unique_ptr<IReader> reader, const INIReadOptions& options = {});

		/// @brief Reader から INI 形式のデータをロードして作成します。
		/// @tparam Reader Reader 型
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @remark ロードに失敗した場合、無効な INI データになります。詳細なエラー情報が必要な場合は LoadResult() を使います。
		template <ReaderObject Reader>
		[[nodiscard]]
		explicit INI(Reader&& reader, const INIReadOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	isValid, isInvalid
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI データが有効であるかを返します。
		/// @return 有効な INI データの場合 true, それ以外の場合は false
		/// @remark 空の INI データも有効です。
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief INI データが無効であるかを返します。
		/// @return 無効な INI データの場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isInvalid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI データが有効であるかを返します。
		/// @return 有効な INI データの場合 true, それ以外の場合は false
		/// @remark isValid() と同じです。データが空であるかは isEmpty() で確認します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief データが空であるかを返します。
		/// @return データが空である場合 true, それ以外の場合は false
		/// @remark 無効な INI データでも、保持しているセクションやプロパティが無ければ true を返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 保持しているデータを消去し、有効な空の INI データにします。
		void clear();

		////////////////////////////////////////////////////////////////
		//
		//	sections
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションの一覧を返します。
		/// @return セクションの一覧
		/// @remark 返される配列の順序は、セクションが追加された順序です。
		[[nodiscard]]
		const Array<INISection>& sections() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションが存在するかを返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @return 指定したセクションが存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasSection(StringView section) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションへの参照を返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @return セクションへの参照
		/// @throw Error 指定したセクションが存在しない場合
		[[nodiscard]]
		const INISection& getSection(StringView section) const;

		/// @brief セクションへの参照を返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @return セクションへの参照
		/// @throw Error 指定したセクションが存在しない場合
		[[nodiscard]]
		INISection& getSection(StringView section);

		////////////////////////////////////////////////////////////////
		//
		//	hasGlobalSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションが存在するかを返します。
		/// @return グローバル（無名）セクションが存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasGlobalSection() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	getGlobalSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションへの参照を返します。
		/// @return グローバル（無名）セクションへの参照
		/// @throw Error グローバル（無名）セクションが存在しない場合
		[[nodiscard]]
		const INISection& getGlobalSection() const;

		/// @brief グローバル（無名）セクションへの参照を返します。
		/// @return グローバル（無名）セクションへの参照
		/// @throw Error グローバル（無名）セクションが存在しない場合
		[[nodiscard]]
		INISection& getGlobalSection();

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションへの参照を返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @return セクションへの参照
		/// @remark getSection() と同じです。存在しない場合は Error を投げます。
		[[nodiscard]]
		const INISection& operator [](StringView section) const;

		/// @brief セクションへの参照を返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @return セクションへの参照
		/// @remark getSection() と同じです。存在しない場合は Error を投げます。
		[[nodiscard]]
		INISection& operator [](StringView section);

		/// @brief グローバル（無名）セクションへの参照を返します。
		/// @return グローバル（無名）セクションへの参照
		/// @remark getGlobalSection() と同じです。存在しない場合は Error を投げます。
		[[nodiscard]]
		const INISection& operator []() const;

		/// @brief グローバル（無名）セクションへの参照を返します。
		/// @return グローバル（無名）セクションへの参照
		/// @remark getGlobalSection() と同じです。存在しない場合は Error を投げます。
		[[nodiscard]]
		INISection& operator []();

		////////////////////////////////////////////////////////////////
		//
		//	hasProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションにプロパティが存在するかを返します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @return プロパティが存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasProperty(StringView section, StringView key) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasGlobalProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションにプロパティが存在するかを返します。
		/// @param key プロパティのキー
		/// @return プロパティが存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasGlobalProperty(StringView key) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	get
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションのプロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @return 変換された値
		/// @throw Error セクションまたはプロパティが存在しない場合、または値の変換に失敗した場合
		template <class Type>
		[[nodiscard]]
		Type get(StringView section, StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	getOr
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションのプロパティ値を指定した型に変換して返します。失敗した場合はデフォルト値を返します。
		/// @tparam Type 取得する型
		/// @tparam U デフォルト値の型
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @param defaultValue デフォルト値
		/// @return 変換された値。セクションまたはプロパティが存在しない場合、または値の変換に失敗した場合は defaultValue
		template <class Type, class U>
		[[nodiscard]]
		Type getOr(StringView section, StringView key, U&& defaultValue) const;

		////////////////////////////////////////////////////////////////
		//
		//	getOpt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションのプロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @return 変換に成功した場合はその値、失敗した場合は none
		/// @remark セクションまたはプロパティが存在しない場合も none を返します。
		template <class Type>
		[[nodiscard]]
		Optional<Type> getOpt(StringView section, StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlobal
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションのプロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param key プロパティのキー
		/// @return 変換された値
		/// @throw Error グローバル（無名）セクションまたはプロパティが存在しない場合、または値の変換に失敗した場合
		template <class Type>
		[[nodiscard]]
		Type getGlobal(StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlobalOr
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションのプロパティ値を指定した型に変換して返します。失敗した場合はデフォルト値を返します。
		/// @tparam Type 取得する型
		/// @tparam U デフォルト値の型
		/// @param key プロパティのキー
		/// @param defaultValue デフォルト値
		/// @return 変換された値。グローバル（無名）セクションまたはプロパティが存在しない場合、または値の変換に失敗した場合は defaultValue
		template <class Type, class U>
		[[nodiscard]]
		Type getGlobalOr(StringView key, U&& defaultValue) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGlobalOpt
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションのプロパティ値を指定した型に変換して返します。
		/// @tparam Type 取得する型
		/// @param key プロパティのキー
		/// @return 変換に成功した場合はその値、失敗した場合は none
		/// @remark グローバル（無名）セクションまたはプロパティが存在しない場合も none を返します。
		template <class Type>
		[[nodiscard]]
		Optional<Type> getGlobalOpt(StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	addSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションを追加します。
		/// @param section 追加するセクション名。空文字列の場合はグローバル（無名）セクション
		/// @remark 既に存在する場合は何もしません。
		void addSection(StringView section);

		////////////////////////////////////////////////////////////////
		//
		//	removeSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief セクションを削除します。
		/// @param section 削除するセクション名。空文字列の場合はグローバル（無名）セクション
		/// @remark 指定したセクションが存在しない場合は何もしません。
		void removeSection(StringView section);

		////////////////////////////////////////////////////////////////
		//
		//	removeGlobalSection
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションを削除します。
		/// @remark グローバル（無名）セクションが存在しない場合は何もしません。
		void removeGlobalSection();

		////////////////////////////////////////////////////////////////
		//
		//	addProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションにプロパティを追加または更新します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @param value プロパティの値
		/// @remark 指定したセクションが存在しない場合は作成されます。
		void addProperty(StringView section, StringView key, String value);

		/// @brief 指定したセクションにプロパティを追加または更新します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key プロパティのキー
		/// @param value プロパティの値
		/// @remark value は Format() により文字列化されます。
		/// @remark 指定したセクションが存在しない場合は作成されます。
		void addProperty(StringView section, StringView key, const Concept::Formattable auto& value);

		////////////////////////////////////////////////////////////////
		//
		//	addGlobalProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションにプロパティを追加または更新します。
		/// @param key プロパティのキー
		/// @param value プロパティの値
		void addGlobalProperty(StringView key, String value);

		/// @brief グローバル（無名）セクションにプロパティを追加または更新します。
		/// @param key プロパティのキー
		/// @param value プロパティの値
		/// @remark value は Format() により文字列化されます。
		void addGlobalProperty(StringView key, const Concept::Formattable auto& value);

		////////////////////////////////////////////////////////////////
		//
		//	removeProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したセクションからプロパティを削除します。
		/// @param section セクション名。空文字列の場合はグローバル（無名）セクション
		/// @param key 削除するプロパティのキー
		/// @remark 指定したセクションまたはプロパティが存在しない場合は何もしません。
		void removeProperty(StringView section, StringView key);

		////////////////////////////////////////////////////////////////
		//
		//	removeGlobalProperty
		//
		////////////////////////////////////////////////////////////////

		/// @brief グローバル（無名）セクションからプロパティを削除します。
		/// @param key 削除するプロパティのキー
		/// @remark グローバル（無名）セクションまたはプロパティが存在しない場合は何もしません。
		void removeGlobalProperty(StringView key);

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータを文字列に変換します。
		/// @param options 書き出しオプション
		/// @return INI 形式のデータ
		[[nodiscard]]
		String format(const INIWriteOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	formatUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータを UTF-8 文字列に変換します。
		/// @param options 書き出しオプション
		/// @return UTF-8 文字列
		[[nodiscard]]
		std::string formatUTF8(const INIWriteOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータをファイルに保存します。
		/// @param path ファイルパス
		/// @param options 書き出しオプション
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(FilePathView path, const INIWriteOptions& options = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	Parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 の文字列から INI データをパースします。
		/// @param s INI 形式の UTF-8 文字列
		/// @param options 読み込みオプション
		/// @param pathHint エラー表示用のパスまたは名前
		/// @return パースに成功した場合は INI データ、失敗した場合は無効な INI データ
		/// @remark 詳細なエラー情報が必要な場合は ParseResult() を使います。
		[[nodiscard]]
		static INI Parse(std::string_view s, const INIReadOptions& options = {}, FilePathView pathHint = U"");

		/// @brief 文字列から INI データをパースします。
		/// @param s INI 形式の文字列
		/// @param options 読み込みオプション
		/// @param pathHint エラー表示用のパスまたは名前
		/// @return パースに成功した場合は INI データ、失敗した場合は無効な INI データ
		/// @remark 詳細なエラー情報が必要な場合は ParseResult() を使います。
		[[nodiscard]]
		static INI Parse(StringView s, const INIReadOptions& options = {}, FilePathView pathHint = U"");

		////////////////////////////////////////////////////////////////
		//
		//	ParseResult
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 の文字列から INI データをパースし、結果またはエラー情報を返します。
		/// @param s INI 形式の UTF-8 文字列
		/// @param options 読み込みオプション
		/// @param pathHint エラー表示用のパスまたは名前
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> ParseResult(std::string_view s, const INIReadOptions& options = {}, FilePathView pathHint = U"");

		/// @brief 文字列から INI データをパースし、結果またはエラー情報を返します。
		/// @param s INI 形式の文字列
		/// @param options 読み込みオプション
		/// @param pathHint エラー表示用のパスまたは名前
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> ParseResult(StringView s, const INIReadOptions& options = {}, FilePathView pathHint = U"");

		////////////////////////////////////////////////////////////////
		//
		//	Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータをファイルからロードします。
		/// @param path ファイルパス
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合は INI データ、失敗した場合は無効な INI データ
		/// @remark 詳細なエラー情報が必要な場合は LoadResult() を使います。
		[[nodiscard]]
		static INI Load(FilePathView path, const INIReadOptions& options = {});

		/// @brief 読み込み位置から末尾までを INI として読み込みます。
		/// @param reader 所有権を移さずに使用する Reader。失敗時も読み込んだ分だけ位置が進みます。
		/// @param options 読み込みオプション
		/// @return 読み込んだ値。失敗した場合は無効な INI 値
		[[nodiscard]]
		static INI Load(IReader& reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードします。
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合は INI データ、失敗した場合は無効な INI データ
		/// @remark 詳細なエラー情報が必要な場合は LoadResult() を使います。
		[[nodiscard]]
		static INI Load(std::unique_ptr<IReader> reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードします。
		/// @tparam Reader Reader 型
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合は INI データ、失敗した場合は無効な INI データ
		/// @remark 詳細なエラー情報が必要な場合は LoadResult() を使います。
		template <ReaderObject Reader>
		[[nodiscard]]
		static INI Load(Reader&& reader, const INIReadOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	LoadResult
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータをファイルからロードし、結果またはエラー情報を返します。
		/// @param path ファイルパス
		/// @param options 読み込みオプション
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> LoadResult(FilePathView path, const INIReadOptions& options = {});

		/// @brief 読み込み位置から末尾までを INI として読み込みます。
		/// @param reader 所有権を移さずに使用する Reader。失敗時も読み込んだ分だけ位置が進みます。
		/// @param options 読み込みオプション
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> LoadResult(IReader& reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードし、結果またはエラー情報を返します。
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> LoadResult(std::unique_ptr<IReader> reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードし、結果またはエラー情報を返します。
		/// @tparam Reader Reader 型
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return 成功した場合は INI データ、失敗した場合はエラー情報の配列
		template <ReaderObject Reader>
		[[nodiscard]]
		static Result<INI, Array<INIParseErrorReason>> LoadResult(Reader&& reader, const INIReadOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	load
		//
		////////////////////////////////////////////////////////////////

		/// @brief INI 形式のデータをファイルからロードし、現在のデータを置き換えます。
		/// @param path ファイルパス
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合、現在のデータは消去され、無効な INI データになります。
		bool load(FilePathView path, const INIReadOptions& options = {});

		/// @brief 読み込み位置から末尾までの INI データで現在の値を置き換えます。
		/// @param reader 所有権を移さずに使用する Reader。失敗時も読み込んだ分だけ位置が進みます。
		/// @param options 読み込みオプション
		/// @return 成功した場合 true、失敗した場合は値を無効にして false
		bool load(IReader& reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードし、現在のデータを置き換えます。
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合、現在のデータは消去され、無効な INI データになります。
		bool load(std::unique_ptr<IReader> reader, const INIReadOptions& options = {});

		/// @brief INI 形式のデータを Reader からロードし、現在のデータを置き換えます。
		/// @tparam Reader Reader 型
		/// @param reader Reader
		/// @param options 読み込みオプション
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合、現在のデータは消去され、無効な INI データになります。
		template <ReaderObject Reader>
		bool load(Reader&& reader, const INIReadOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-8 の文字列から INI データをパースし、現在のデータを置き換えます。
		/// @param s INI 形式の UTF-8 文字列
		/// @param options 読み込みオプション
		/// @return パースに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合、現在のデータは消去され、無効な INI データになります。
		bool parse(std::string_view s, const INIReadOptions& options = {});

		/// @brief 文字列から INI データをパースし、現在のデータを置き換えます。
		/// @param s INI 形式の文字列
		/// @param options 読み込みオプション
		/// @return パースに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合、現在のデータは消去され、無効な INI データになります。
		bool parse(StringView s, const INIReadOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	Invalid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 無効な INI データを作成します。
		/// @return 無効な INI データ
		[[nodiscard]]
		static INI Invalid();

	private:

		static constexpr StringView GlobalSection{};

		Array<INISection> m_sections;

		HashMap<String, size_t> m_sectionIndex;

		bool m_isValid = true;

		const String* getPropertyValue(StringView section, StringView key) const;
	};
}

# include "detail/INI.ipp"
