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
# include <memory>
# include <ranges>
# include <variant>
# include "Common.hpp"
# include "Array.hpp"
# include "String.hpp"
# include "Blob.hpp"
# include "Error.hpp"
# include "Optional.hpp"
# include "IntToString.hpp"
# include "JSONValueType.hpp"
# include "JSONPointer.hpp"
# include "PredefinedYesNo.hpp"
// Keep the underlying library's literals out of the global namespace.
# ifndef JSON_USE_GLOBAL_UDLS
# define JSON_USE_GLOBAL_UDLS 0
# endif
SIV3D_DISABLE_MSVC_WARNINGS_PUSH(26819)
# include <ThirdParty/nlohmann/json.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	class JSON;
	class JSONIterator;
	class JSONConstIterator;

	////////////////////////////////////////////////////////////////
	//
	//	JSON
	//
	////////////////////////////////////////////////////////////////

	/// @brief 挿入順を保持する JSON データ。
	/// @remark 読み取りには `const JSON` を使います。存在しないキーを `[]` で指定すると、非 const では null の要素を追加し、const では Error を送出します。
	/// @remark `[]`、`at()`、`find()`、イテレータから得る子要素は親の値への参照です。親の破棄、代入、要素の追加・削除で無効になることがあります。
	/// @remark `JSON child = data[U"items"];` は子要素を参照します。`child = other;` と代入すると、参照中の子要素に `other` の内容を書き込みます。
	/// @remark 親と独立した値を作るには `clone()` を、配列の値だけを走査するには `arrayView()` を使用します。
	/// @remark const の親から得た参照を非 const の変数にコピーすると、非 const の要素アクセスや変更時に参照先を複製して独立した値になります。
	class JSON
	{
	public:

		/// @brief 挿入順を保持する、JSON 値の格納に使う型
		using json_base			= nlohmann::ordered_json;

		/// @brief 子要素を走査するイテレータ型
		using iterator			= JSONIterator;

		/// @brief 子要素を読み取り専用で走査するイテレータ型
		using const_iterator	= JSONConstIterator;

		template <bool Const>
		class BasicArrayView;

		/// @brief JSON 配列の要素を編集できるビュー
		using ArrayView = BasicArrayView<false>;

		/// @brief JSON 配列の要素を読み取り専用で走査するビュー
		using ConstArrayView = BasicArrayView<true>;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON の `null` を作成します。
		/// @remark `JSON data;` と `JSON(nullptr)` は `null` です。初期化子リストの `JSON{ nullptr }` は配列 `[null]` になります。
		/// @remark `null` も `Invalid` も `bool` に変換すると `false` です。パースに失敗したかは `isInvalid()` で判定します。
		[[nodiscard]]
		JSON(std::nullptr_t = nullptr);

		/// @brief 指定した種類の JSON 値を作成します。
		/// @param valueType 値の種類。例えば `JSONValueType::Object` で空のオブジェクト、`JSONValueType::Array` で空の配列になります。
		[[nodiscard]]
		explicit JSON(JSONValueType valueType);

		/// @brief 値から JSON を作成します。UTF-32 の文字列・文字列ビュー・文字列ポインタは JSON 文字列になります。
		/// @param value 値
		/// @pre 文字列は型に対応した有効な UTF-8 または UTF-32 である必要があります。
		template <class Type>
			requires std::constructible_from<JSON::json_base, Type>
		[[nodiscard]]
		JSON(Type&& value);
		
		/// @brief 初期化子リストから JSON を作成します。`JSON{ 42 }` は `[42]`、`JSON(42)` は `42` です。
		/// @param init 要素
		/// @param typeDeduction キーと値のペアのリストをオブジェクトとして推定するか
		/// @param manualType typeDeduction が false の場合の型（Array または Object）
		[[nodiscard]]
		JSON(JSON::json_base::initializer_list_t init, bool typeDeduction = true, JSONValueType manualType = JSONValueType::Array);

		/// @brief イテレータ範囲の値から JSON 配列を作成します。
		/// @param first 範囲の先頭
		/// @param last 範囲の終端
		/// @pre 各要素は json_base に変換できる必要があります。
		template <std::input_iterator Iterator>
		[[nodiscard]]
		JSON(Iterator first, Iterator last);

		/// @brief 既存の JSON 値を参照します。この参照への代入は参照先に反映されます。
		/// @param json 参照する値。使用中は参照先を有効に保ってください。
		[[nodiscard]]
		explicit JSON(std::reference_wrapper<json_base> json);

		/// @brief 既存の JSON 値を読み取り専用で参照します。変更時には独立した値になります。
		/// @param json 参照する値。使用中は参照先を有効に保ってください。
		[[nodiscard]]
		explicit JSON(std::reference_wrapper<const json_base> json);
		
		/// @brief 所有する値は複製し、子要素などの参照は同じ参照先を引き継ぎます。
		/// @param other コピー元
		/// @see clone()
		[[nodiscard]]
		JSON(const JSON& other) = default;

		/// @brief 所有する値をムーブします。参照の場合はその参照を引き継ぎます。
		/// @param other ムーブ元
		[[nodiscard]]
		JSON(JSON&& other) = default;

		////////////////////////////////////////////////////////////////
		//
		//	load
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON ファイルを読み込みます。
		/// @param path ファイルパス
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗時は値が Invalid になります。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		bool load(FilePathView path, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief 読み込み位置から末尾までの JSON データで現在の値を置き換えます。
		/// @param reader 所有権を移さずに使用する Reader。失敗時も読み込んだ分だけ位置が進みます。
		/// @param allowExceptions 失敗時に例外を投げるか
		/// @return 成功した場合 true、失敗した場合は値を無効にして false
		/// @throw Error allowExceptions が Yes で読み込みまたはパースに失敗した場合
		bool load(IReader& reader, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON ファイルを読み込みます。
		/// @param reader Reader オブジェクト
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗時は値が Invalid になります。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		bool load(std::unique_ptr<IReader> reader, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON ファイルを読み込みます。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader Reader オブジェクト
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return ロードに成功した場合 true, それ以外の場合は false
		/// @remark 失敗時は値が Invalid になります。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		template <ReaderObject Reader>
		bool load(Reader&& reader, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON 文字列をパースします。
		/// @param s 文字列
		/// @param allowExceptions 例外を発生させるか
		/// @return パースに成功した場合 true, それ以外の場合は false
		/// @remark 失敗時は値が Invalid になります。受理する構文は `Parse()` と同じです。
		/// @throw Error allowExceptions が Yes でパースできない場合
		bool parse(std::string_view s, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON 文字列をパースします。
		/// @param s 文字列
		/// @param allowExceptions 例外を発生させるか
		/// @return パースに成功した場合 true, それ以外の場合は false
		/// @remark 失敗時は値が Invalid になります。受理する構文は `Parse()` と同じです。
		/// @throw Error allowExceptions が Yes でパースできない場合
		bool parse(StringView s, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	operator = 
		//
		////////////////////////////////////////////////////////////////

		/// @brief UTF-32 文字列を JSON 文字列として代入します。
		/// @param value ヌル終端された有効な UTF-32 文字列
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(const char32* value);

		/// @brief ビューの範囲を JSON 文字列として代入します。
		/// @param value 有効な UTF-32 文字列
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(std::u32string_view value);

		/// @brief ビューの範囲を JSON 文字列として代入します。
		/// @param value 有効な UTF-32 文字列
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(StringView value);

		/// @brief JSON 値をコピー代入します。代入元が参照の場合は参照先の値をコピーします。
		/// @param value 代入する JSON 値
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(const JSON& value);

		/// @brief 両方が値を所有していればムーブし、どちらかが参照の場合は値をコピーします。
		/// @param value 代入する JSON 値
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(JSON&& value);

		/// @brief JSON 値をコピー代入します。代入元が参照の場合は参照先の値をコピーします。
		/// @param value 代入する JSON 値
		/// @return *this
		/// @see @ref json_assign_value "代入と参照先の扱い"
		JSON& operator =(JSON& value);

		/// @brief 値を JSON に変換して代入します。
		/// @anchor json_assign_value
		/// @param value 数値、文字列、`bool`、`nullptr` など JSON に変換できる値
		/// @return *this
		/// @remark 変更可能な子要素への代入は親に反映されます。`const` の親から取得した子要素を変数にコピーして代入した場合、親は変わりません。
		/// @remark 同じオブジェクトにキーを追加すると、既存の要素への参照が無効になることがあります。別のキーに値をコピーするときは、代入の右辺で `clone()` を使います。
		/// @par 得点を記録してから現在の得点をリセットする例
		/// @code
		/// # include <Siv3D.hpp>
		///
		/// void Main()
		/// {
		/// 	JSON data;
		/// 	data[U"score"] = 50000;
		/// 	data[U"record"] = data[U"score"].clone();
		/// 	data[U"score"] = 0;
		///
		/// 	Print << data.format();
		/// 	while (System::Update()) {}
		/// }
		/// @endcode
		template <class Type>
			requires (not std::same_as<std::remove_cvref_t<Type>, JSON>)
		JSON& operator =(Type&& value);

		////////////////////////////////////////////////////////////////
		//
		//	clone
		//
		////////////////////////////////////////////////////////////////

		/// @brief 参照の場合も、子要素を含む値全体を複製します。
		/// @return 元の値から独立した JSON
		/// @remark 関数内で作成した JSON から子オブジェクトを返す場合、`clone()` を使用してください。
		[[nodiscard]]
		JSON clone() const;

		////////////////////////////////////////////////////////////////
		//
		//	getType
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値の型を取得します。
		/// @return 値の型
		[[nodiscard]]
		JSONValueType getType() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isNull
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値の型が null であるかを返します。 
		/// @return 値の型が null である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isNull() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isBool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値の型が bool であるかを返します。 
		/// @return 値の型が bool である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isBool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isNumber
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が数値型（整数型、符号なし整数型、浮動小数点数型）であるかを返します。 
		/// @return 値が数値型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isNumber() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isInt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が整数型（整数型、符号なし整数型）であるかを返します。 
		/// @return 値が整数型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isInt() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isUint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が符号なし整数型であるかを返します。 
		/// @return 値が符号なし整数型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isUint() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isFloat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が浮動小数点数型であるかを返します。 
		/// @return 値が浮動小数点数型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isFloat() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isString
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が文字列型であるかを返します。 
		/// @return 値が文字列型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isString() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isPrimitive
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値がプリミティブ型（null, bool, 数値型, 文字列型、バイナリデータ型）であるかを返します。 
		/// @return 値がプリミティブ型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isPrimitive() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isArray
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が配列型であるかを返します。 
		/// @return 値が配列型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isArray() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isObject
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値がオブジェクト型であるかを返します。
		/// @return 値がオブジェクト型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isObject() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isBinary
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値がバイナリデータ型であるかを返します。 
		/// @return 値がバイナリデータ型である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isBinary() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isInvalid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が不正であるかを返します。
		/// @return 値が不正である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isInvalid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が null でも Invalid でもないかを返します。
		/// @return 値が null でも Invalid でもない場合 true, それ以外の場合は false
		/// @remark `if (JSON(false))` の条件は成立します。格納した真偽値は `get<bool>()` で取得します。
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasElement
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したキーの要素が存在するかを返します。
		/// @param key キー
		/// @return 要素が存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasElement(std::string_view key) const;

		/// @brief 指定したキーの要素が存在するかを返します。
		/// @param key キー
		/// @return 要素が存在する場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasElement(StringView key) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したキーの要素が存在するかを返します。
		/// @param key キー
		/// @return 要素が存在する場合 true, それ以外の場合は false
		/// @remark `hasElement` と同じです。
		[[nodiscard]]
		bool contains(std::string_view key) const;

		/// @brief 指定したキーの要素が存在するかを返します。
		/// @param key キー
		/// @return 要素が存在する場合 true, それ以外の場合は false
		/// @remark `hasElement` と同じです。
		[[nodiscard]]
		bool contains(StringView key) const;

		/// @brief 指定したパスに値が存在するかを返します。
		/// @param path JSON Pointer
		/// @return 値が存在する場合は true。値が null の場合も true
		/// @remark 値も必要な場合は find() で存在確認と取得を一度に行えます。
		[[nodiscard]]
		bool contains(const JSONPointer& path) const;

		////////////////////////////////////////////////////////////////
		//
		//	find
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したパスにある値を取得します。要素の追加や配列の拡張は行いません。
		/// @anchor json_pointer_access
		/// @param path JSON Pointer。ルートを指す場合はこの値自身を取得します。
		/// @return 既存の値を参照する JSON。キーがない、添字が不正、または途中でたどれない場合は none
		/// @remark 配列の添字は 0 または先頭に 0 のない 10 進整数です。オブジェクトでは数字や - もキーとして扱います。
		/// @remark 結果は親の破棄や構造変更で無効になることがあります。値を独立して保持するには clone() を使います。
		/// @remark 値を持つ `Optional<JSON>` 同士の代入は、以前の検索結果が参照する値を書き換えることがあります。検索ごとに変数を初期化してください。
		/// @remark 変更可能な参照への代入は親に反映されます。読み取り専用の子を非 const 変数にコピーしてから変更可能な参照を取得すると、子の内容が複製されます。
		[[nodiscard]]
		Optional<JSON> find(const JSONPointer& path) & SIV3D_LIFETIMEBOUND;

		/// @brief 指定したパスにある値を読み取り専用で取得します。
		/// @param path JSON Pointer
		/// @return 既存の値を参照する JSON。パスをたどれない場合は none
		/// @see @ref json_pointer_access "JSON Pointer による参照"
		[[nodiscard]]
		Optional<JSON> find(const JSONPointer& path) const& SIV3D_LIFETIMEBOUND;

		Optional<JSON> find(const JSONPointer&) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	at
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したパスにある既存の値を取得します。
		/// @param path JSON Pointer
		/// @return 変更可能な値を参照する JSON
		/// @throws Error パスをたどれない場合
		/// @see @ref json_pointer_access "JSON Pointer による参照"
		[[nodiscard]]
		JSON at(const JSONPointer& path) & SIV3D_LIFETIMEBOUND;

		/// @brief 指定したパスにある既存の値を読み取り専用で取得します。
		/// @param path JSON Pointer
		/// @return 読み取り専用の値を参照する JSON
		/// @throws Error パスをたどれない場合
		/// @see @ref json_pointer_access "JSON Pointer による参照"
		[[nodiscard]]
		const JSON at(const JSONPointer& path) const& SIV3D_LIFETIMEBOUND;

		const JSON at(const JSONPointer&) const&& = delete;

		////////////////////////////////////////////////////////////////
		//
		//	size
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の要素数またはオブジェクトのキーの数を返します。
		/// @return 配列の要素数またはオブジェクトのキーの数。null は 0、その他の値は 1
		[[nodiscard]]
		size_t size() const noexcept;
		
		////////////////////////////////////////////////////////////////
		//
		//	getString
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が文字列の場合、String として返します。
		/// @return 値
		/// @throw Error JSON の値が文字列でない場合
		[[nodiscard]]
		String getString() const;

		////////////////////////////////////////////////////////////////
		//
		//	getUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値が文字列の場合、UTF-8 文字列として返します。
		/// @return 値
		/// @throw Error JSON の値が文字列でない場合
		[[nodiscard]]
		std::string getUTF8() const;

		////////////////////////////////////////////////////////////////
		//
		//	getBinary
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値がバイナリデータの場合、そのバイナリデータを返します。
		/// @return バイナリデータ
		/// @throw Error JSON の値がバイナリデータでない場合
		[[nodiscard]]
		Blob getBinary() const;

		////////////////////////////////////////////////////////////////
		//
		//	get
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値を Type 型として取得します。
		/// @tparam Type 値の型
		/// @return 値
		/// @throw Error JSON の値を Type 型に変換できない場合
		/// @remark 浮動小数点数を整数に変換するときは小数部分を 0 方向に切り捨てます。
		/// 非有限値、または切り捨て後に変換先の範囲に収まらない値は変換できません。
		/// 整数同士の変換では範囲を検査しません。例えば `uint8` に変換するとき、`256` は 0 になり、`256.0` は変換に失敗します。
		template <class Type>
		[[nodiscard]]
		Type get() const;

		////////////////////////////////////////////////////////////////
		//
		//	getOr
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値を Type 型として取得します。取得できなかった場合は defaultValue を返します。
		/// @tparam Type 値の型
		/// @tparam U 取得できなかった場合に返す値の型
		/// @param defaultValue 取得できなかった場合に返す値（変数または一時値）
		/// @return 値
		/// @remark `config[U"mute"].getOr<bool>(false)` では `[]` が先に実行されます。省略可能な項目は `find()` で検索します。
		/// @code
		/// const auto mute = config.find(U"/mute"_jsonPointer);
		/// const bool muted = (mute && mute->getOr<bool>(false));
		/// @endcode
		/// @see JSON::get() 数値変換の規則
		template <class Type, class U>
		[[nodiscard]]
		Type getOr(U&& defaultValue) const;

		////////////////////////////////////////////////////////////////
		//
		//	getOpt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値を Type 型として取得します。
		/// @tparam Type 値の型
		/// @return 値。取得できなかった場合は none
		/// @see JSON::get() 数値変換の規則
		template <class Type>
		[[nodiscard]]
		Optional<Type> getOpt() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator []
		//
		////////////////////////////////////////////////////////////////

		/// @brief オブジェクトの指定したキーの要素を返します。
		/// @param key キー
		/// @return 親を参照する要素
		/// @remark キーがなければ null の要素を追加します。値が null の場合はオブジェクトになります。
		[[nodiscard]]
		JSON operator [](std::string_view key);

		/// @brief オブジェクトの指定したキーの要素を返します。
		/// @param key キー
		/// @return 親を参照する要素
		/// @throw Error オブジェクトでない場合、またはキーがない場合
		[[nodiscard]]
		const JSON operator [](std::string_view key) const;

		/// @brief オブジェクトの指定したキーの要素を返します。
		/// @param key キー
		/// @return 親を参照する要素
		/// @remark キーがなければ null の要素を追加します。値が null の場合はオブジェクトになります。
		[[nodiscard]]
		JSON operator [](StringView key);

		/// @brief オブジェクトの指定したキーの要素を返します。
		/// @param key キー
		/// @return 親を参照する要素
		/// @throw Error オブジェクトでない場合、またはキーがない場合
		[[nodiscard]]
		const JSON operator [](StringView key) const;

		/// @brief 配列の指定したインデックスの要素を返します。
		/// @param index インデックス
		/// @return 親を参照する要素
		/// @throw Error 配列でない場合、またはインデックスが範囲外の場合
		[[nodiscard]]
		JSON operator [](size_t index);

		/// @brief 配列の指定したインデックスの要素を返します。
		/// @param index インデックス
		/// @return 親を参照する要素
		/// @throw Error 配列でない場合、またはインデックスが範囲外の場合
		[[nodiscard]]
		const JSON operator [](size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	push_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾に値のコピーを追加します。
		/// @param value 追加する値
		/// @remark 値が null の場合は配列になります。
		void push_back(const JSON& value);

		////////////////////////////////////////////////////////////////
		//
		//	pop_back
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の末尾の要素を削除します。
		/// @throw Error 配列でない場合、または配列が空の場合
		void pop_back();

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値の型はそのままで、値を空にします。
		/// @remark 配列の場合は要素をすべて削除します。数値型の場合は 0 に、bool 型の場合は false になります。
		void clear();

		////////////////////////////////////////////////////////////////
		//
		//	erase
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定したキーの要素を削除します。
		/// @param key キー
		void erase(std::string_view key);

		/// @brief 指定したキーの要素を削除します。
		/// @param key キー
		void erase(StringView key);

		/// @brief 指定したインデックスの要素を削除します。
		/// @param index インデックス
		/// @throw Error JSON の値が配列でない場合、またはインデックスが範囲外の場合
		void erase(size_t index);

		////////////////////////////////////////////////////////////////
		//
		//	arrayView
		//
		////////////////////////////////////////////////////////////////

		/// @brief 配列の値だけを先頭から順に走査します。
		/// @anchor json_array_view
		/// @return 各要素を参照する `JSON` を返すビュー。要素の変更は配列に反映されます。
		/// @throw Error 配列でない場合
		/// @remark 添字を文字列に変換する処理を省きます。添字も必要な場合は `for (const auto& [index, value] : array)` を使います。
		/// @remark 子配列を走査するときは親を変数に保持してください。走査中は配列への要素の追加・削除を避け、要素を独立して保持するには `clone()` を使います。
		/// @code
		/// for (const auto& player : data[U"players"].arrayView())
		/// {
		///     Print << player[U"name"].getString();
		/// }
		/// for (auto player : data[U"players"].arrayView())
		/// {
		///     player[U"ready"] = true;
		/// }
		/// @endcode
		[[nodiscard]]
		ArrayView arrayView() & SIV3D_LIFETIMEBOUND;

		/// @brief 配列の値だけを読み取り専用で走査します。
		/// @return 各要素を参照する `const JSON` を返すビュー
		/// @throw Error 配列でない場合
		/// @remark `for (const auto& item : array.arrayView())` と書くと、子要素の読み取り時にも複製が発生しません。
		/// @see @ref json_array_view "配列の走査と寿命"
		[[nodiscard]]
		ConstArrayView arrayView() const& SIV3D_LIFETIMEBOUND;

		/// @brief 子要素または一時的な JSON 配列の値だけを走査します。
		/// @return 子要素なら親の配列を参照し、所有する配列ならその内容をムーブして保持するビュー
		/// @throw Error 配列でない場合
		/// @see @ref json_array_view "配列の走査と寿命"
		[[nodiscard]]
		ArrayView arrayView() &&;

		/// @brief 子要素または一時的な JSON 配列の値だけを読み取り専用で走査します。
		/// @return 子要素なら親の配列を参照し、所有する配列ならその内容を複製して保持するビュー
		/// @throw Error 配列でない場合
		/// @see @ref json_array_view "配列の走査と寿命"
		[[nodiscard]]
		ConstArrayView arrayView() const&&;

		////////////////////////////////////////////////////////////////
		//
		//	begin, end
		//
		////////////////////////////////////////////////////////////////

		/// @brief オブジェクトまたは配列の要素の先頭を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の先頭を指すイテレータ
		[[nodiscard]]
		iterator begin();

		/// @brief オブジェクトまたは配列の要素の終端位置を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の終端位置を指すイテレータ
		[[nodiscard]]
		iterator end();

		/// @brief オブジェクトまたは配列の要素の先頭を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の先頭を指すイテレータ
		[[nodiscard]]
		const_iterator begin() const noexcept;

		/// @brief オブジェクトまたは配列の要素の終端位置を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator end() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	cbegin, cend
		//
		////////////////////////////////////////////////////////////////

		/// @brief オブジェクトまたは配列の要素の先頭を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の先頭を指すイテレータ
		[[nodiscard]]
		const_iterator cbegin() const noexcept;

		/// @brief オブジェクトまたは配列の要素の終端位置を指すイテレータを返します。
		/// @return オブジェクトまたは配列の要素の終端位置を指すイテレータ
		[[nodiscard]]
		const_iterator cend() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	flatten
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON ポインタとプリミティブ型の値のペアからなる JSON オブジェクトに変換した結果を返します。
		/// @return JSON オブジェクト
		/// @remark 空の配列とオブジェクトは null になり、`unflatten()` では復元できません。
		[[nodiscard]]
		JSON flatten() const;

		////////////////////////////////////////////////////////////////
		//
		//	unflatten
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON ポインタと値のオブジェクトから階層を復元します。
		/// @remark 空のコンテナは null になり、数字のキーは配列のインデックスと解釈されることがあります。
		/// @return JSON オブジェクト
		[[nodiscard]]
		JSON unflatten() const;

		////////////////////////////////////////////////////////////////
		//
		//	format
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データを文字列にフォーマットした結果を返します。
		/// @param indent インデントの文字（空白またはタブ）
		/// @param spaceCount インデントの文字数（INT_MAX 以下）
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return フォーマットされた JSON データ
		[[nodiscard]]
		String format(char32 indent = U' ', size_t spaceCount = 2, EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	formatUTF8
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データを UTF-8 文字列にフォーマットした結果を返します。
		/// @param indent インデントの文字（空白またはタブ）
		/// @param spaceCount インデントの文字数（INT_MAX 以下）
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return フォーマットされた JSON データ
		[[nodiscard]]
		std::string formatUTF8(char32 indent = U' ', size_t spaceCount = 2, EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	formatMinified
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データを最小限の文字列にフォーマットした結果を返します。
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return フォーマットされた JSON データ
		[[nodiscard]]
		String formatMinified(EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	formatUTF8Minified
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データを最小限の UTF-8 文字列にフォーマットした結果を返します。
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return フォーマットされた JSON データ
		[[nodiscard]]
		std::string formatUTF8Minified(EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データをファイルに保存します。
		/// @param path 保存するファイルのパス
		/// @param indent インデントの文字（空白またはタブ）
		/// @param spaceCount インデントの文字数（INT_MAX 以下）
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return ファイルを開き、書き込みとクローズに成功した場合は true、それ以外の場合は false
		/// @remark 保存前に値全体を検査し、Invalid が含まれる場合はファイルを開きません。
		/// @remark 書式化で例外が発生した場合は、ファイルを開かずに例外を送出します。書き込み開始後に失敗した場合、元の内容は復元されません。
		bool save(FilePathView path, char32 indent = U' ', size_t spaceCount = 2, EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveMinified
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON データを最小限の形式でファイルに保存します。
		/// @param path 保存するファイルのパス
		/// @param ensureAscii ASCII 文字のみにエンコードするか
		/// @return 保存に成功した場合は true、それ以外の場合は false
		/// @see Invalid の検査、例外と保存失敗時のファイルの扱いは `save()` と同じです。
		bool saveMinified(FilePathView path, EnsureAscii ensureAscii = EnsureAscii::No) const;

		////////////////////////////////////////////////////////////////
		//
		//	base
		//
		////////////////////////////////////////////////////////////////

		/// @brief 格納している JSON 値または参照先を複製せずに取得します。
		/// @return 元の値への読み取り専用の参照。元の値が有効な間だけ使用できます。
		[[nodiscard]]
		const json_base& base() const;

		////////////////////////////////////////////////////////////////
		//
		//	toBSON
		//
		////////////////////////////////////////////////////////////////

		/// @brief BSON 形式にシリアライズした結果を返します。
		/// @return BSON データ
		/// @pre ルートはオブジェクトである必要があります。
		/// @remark INT64_MAX を超える符号なし整数は BSON Timestamp（型コード 0x11）として表現されます。
		[[nodiscard]]
		Blob toBSON() const;

		////////////////////////////////////////////////////////////////
		//
		//	toCBOR
		//
		////////////////////////////////////////////////////////////////

		/// @brief CBOR 形式にシリアライズした結果を返します。
		/// @return CBOR データ
		[[nodiscard]]
		Blob toCBOR() const;

		////////////////////////////////////////////////////////////////
		//
		//	toMessagePack
		//
		////////////////////////////////////////////////////////////////

		/// @brief MessagePack 形式にシリアライズした結果を返します。
		/// @return MessagePack データ
		[[nodiscard]]
		Blob toMessagePack() const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON オブジェクトを交換します。
		/// @param other 交換する JSON オブジェクト
		/// @remark 所有値・参照の状態を交換します。子要素を参照する 2 つの変数を交換しても、親の要素は書き換えません。
		void swap(JSON& other) noexcept;

		/// @brief 2 つの JSON オブジェクトを交換します。
		/// @param lhs JSON オブジェクト
		/// @param rhs JSON オブジェクト
		friend void swap(JSON& lhs, JSON& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	operator ==
		//
		////////////////////////////////////////////////////////////////

		/// @brief 値を比較します。オブジェクトではキーの挿入順も比較に含まれます。
		friend bool operator ==(const JSON& lhs, const JSON& rhs) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Load
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON ファイルをロードして JSON オブジェクトを返します。
		/// @param path ファイルパス
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return 読み込んだ値。入力を読み込めない、またはパースできない場合は Invalid
		/// @remark UTF-8（BOM は任意）と BOM 付き UTF-16LE / UTF-16BE を読み込みます。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		[[nodiscard]]
		static JSON Load(FilePathView path, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief 読み込み位置から末尾までを JSON として読み込みます。
		/// @param reader 所有権を移さずに使用する Reader。失敗時も読み込んだ分だけ位置が進みます。
		/// @param allowExceptions 失敗時に例外を投げるか
		/// @return 読み込んだ値。失敗した場合は無効な JSON 値
		/// @throw Error allowExceptions が Yes で読み込みまたはパースに失敗した場合
		[[nodiscard]]
		static JSON Load(IReader& reader, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON ファイルをロードして JSON オブジェクトを返します。
		/// @param reader Reader オブジェクト
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return 読み込んだ値。入力を読み込めない、またはパースできない場合は Invalid
		/// @remark UTF-8（BOM は任意）と BOM 付き UTF-16LE / UTF-16BE を読み込みます。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		[[nodiscard]]
		static JSON Load(std::unique_ptr<IReader> reader, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON ファイルをロードして JSON オブジェクトを返します。
		/// @tparam Reader Reader オブジェクトの型
		/// @param reader Reader オブジェクト
		/// @param allowExceptions ロードに失敗した場合に例外を発生させるか
		/// @return 読み込んだ値。入力を読み込めない、またはパースできない場合は Invalid
		/// @remark UTF-8（BOM は任意）と BOM 付き UTF-16LE / UTF-16BE を読み込みます。
		/// @throw Error allowExceptions が Yes で入力を読み込めない、またはパースできない場合
		template <ReaderObject Reader>
		[[nodiscard]]
		static JSON Load(Reader&& reader, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	Parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON 文字列をパースして JSON オブジェクトを返します。
		/// @param s 文字列
		/// @param allowExceptions 例外を発生させるか
		/// @return パースした値。構文・文字コード・数値の表現範囲が不正な場合は Invalid
		/// @remark C / C++ 形式のコメントを許可します。重複キーは最後の値を採用します。
		/// @remark 整数は int64 / uint64、その他の数値は double で保持します。整数の範囲を超える値は double になり精度を失うことがあります。
		/// @throw Error allowExceptions が Yes でパースできない場合
		[[nodiscard]]
		static JSON Parse(std::string_view s, AllowExceptions allowExceptions = AllowExceptions::No);

		/// @brief JSON 文字列をパースして JSON オブジェクトを返します。
		/// @param s 文字列
		/// @param allowExceptions 例外を発生させるか
		/// @return パースした値。構文・文字コード・数値の表現範囲が不正な場合は Invalid
		/// @remark C / C++ 形式のコメントを許可します。重複キーは最後の値を採用します。
		/// @remark 整数は int64 / uint64、その他の数値は double で保持します。整数の範囲を超える値は double になり精度を失うことがあります。
		/// @throw Error allowExceptions が Yes でパースできない場合
		[[nodiscard]]
		static JSON Parse(StringView s, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	FromBSON
		//
		////////////////////////////////////////////////////////////////

		/// @brief BSON 形式のデータを JSON オブジェクトとして読み込みます。
		/// @param bson BSON データ
		/// @param allowExceptions パースに失敗した場合に例外を投げるか
		/// @return 読み込んだ JSON オブジェクト。パース失敗時は既定で Invalid（`isInvalid()` が true）
		/// @throw Error `AllowExceptions::Yes` を指定してパースに失敗した場合
		[[nodiscard]]
		static JSON FromBSON(const Blob& bson, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	FromCBOR
		//
		////////////////////////////////////////////////////////////////

		/// @brief CBOR 形式のデータを JSON 値として読み込みます。
		/// @param cbor CBOR データ
		/// @param allowExceptions パースに失敗した場合に例外を投げるか
		/// @return 読み込んだ JSON 値。パース失敗時は既定で Invalid（`isInvalid()` で `null` と区別可能）
		/// @throw Error `AllowExceptions::Yes` を指定してパースに失敗した場合
		[[nodiscard]]
		static JSON FromCBOR(const Blob& cbor, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	FromMessagePack
		//
		////////////////////////////////////////////////////////////////

		/// @brief MessagePack 形式のデータを JSON 値として読み込みます。
		/// @param msgpack MessagePack データ
		/// @param allowExceptions パースに失敗した場合に例外を投げるか
		/// @return 読み込んだ JSON 値。パース失敗時は既定で Invalid（`isInvalid()` で `null` と区別可能）
		/// @throw Error `AllowExceptions::Yes` を指定してパースに失敗した場合
		[[nodiscard]]
		static JSON FromMessagePack(const Blob& msgpack, AllowExceptions allowExceptions = AllowExceptions::No);

		////////////////////////////////////////////////////////////////
		//
		//	EmptyArray
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の配列を持つ JSON オブジェクトを作成します。
		/// @return JSON オブジェクト
		[[nodiscard]]
		static JSON EmptyArray();

		////////////////////////////////////////////////////////////////
		//
		//	EmptyObject
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のオブジェクトを持つ JSON オブジェクトを作成します。
		/// @return JSON オブジェクト
		[[nodiscard]]
		static JSON EmptyObject();

		////////////////////////////////////////////////////////////////
		//
		//	EmptyBinary
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のバイナリデータを持つ JSON オブジェクトを作成します。
		/// @return JSON オブジェクト
		[[nodiscard]]
		static JSON EmptyBinary();

		////////////////////////////////////////////////////////////////
		//
		//	Invalid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 不正な JSON オブジェクトを作成します。
		/// @return 不正な JSON オブジェクト
		[[nodiscard]]
		static JSON Invalid();

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief JSON オブジェクトを文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value JSON オブジェクト
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const JSON& value);

	private:

		std::variant<json_base, std::reference_wrapper<json_base>, std::reference_wrapper<const json_base>> m_json;

		[[nodiscard]]
		json_base& getRef();

		[[nodiscard]]
		const json_base& getConstRef() const;
	};

	namespace detail
	{
		template <class Element>
		class JSONArrayIterator
		{
		public:

			using iterator_concept = std::forward_iterator_tag;
			using value_type = JSON;
			using difference_type = std::ptrdiff_t;

			JSONArrayIterator() = default;

			explicit JSONArrayIterator(Element* current) noexcept
				: m_current{ current } {}

			[[nodiscard]]
			std::conditional_t<std::is_const_v<Element>, const JSON, JSON> operator *() const
			{
				return JSON(std::ref(*m_current));
			}

			JSONArrayIterator& operator ++() noexcept
			{
				++m_current;
				return *this;
			}

			JSONArrayIterator operator ++(int) noexcept
			{
				const auto old = *this;
				++(*this);
				return old;
			}

			friend bool operator ==(const JSONArrayIterator&, const JSONArrayIterator&) = default;

		private:

			Element* m_current = nullptr;
		};
	}

	////////////////////////////////////////////////////////////////
	//
	//	JSON::BasicArrayView
	//
	////////////////////////////////////////////////////////////////

	/// @brief 配列の値だけを走査するビュー
	/// @see JSON::arrayView()
	template <bool Const>
	class JSON::BasicArrayView : public std::ranges::view_interface<BasicArrayView<Const>>
	{
		using Element = std::conditional_t<Const, const json_base, json_base>;
		using ArrayType = std::conditional_t<Const, const json_base::array_t, json_base::array_t>;

	public:

		using iterator = detail::JSONArrayIterator<Element>;

		/// @brief 先頭を指すイテレータを返します。
		[[nodiscard]]
		iterator begin() const noexcept;

		/// @brief 終端を指すイテレータを返します。
		[[nodiscard]]
		iterator end() const noexcept;

		/// @brief 配列の要素数を返します。
		[[nodiscard]]
		size_t size() const noexcept;

		/// @brief 配列が空であるかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

	private:

		friend class JSON;

		explicit BasicArrayView(Element& value, bool takeOwnership);

		std::shared_ptr<ArrayType> m_array;
	};

	////////////////////////////////////////////////////////////////
	//
	//	ToJSON
	//
	////////////////////////////////////////////////////////////////

	/// @brief 値を JSON に変換します。
	/// @tparam Type 変換元の型
	/// @param value JSON に変換できる値
	/// @return 変換した JSON 値。例えば `ToJSON(42)` は数値の `42` です。
	template <class Type>
		requires std::constructible_from<JSON::json_base, Type>
	[[nodiscard]]
	JSON ToJSON(Type&& value);

	////////////////////////////////////////////////////////////////
	//
	//	FromJSON
	//
	////////////////////////////////////////////////////////////////

	/// @brief JSON 値を指定した型に変換します。
	/// @tparam Type 変換先の型
	/// @param json 変換する JSON 値
	/// @return 変換した値
	/// @throws Error JSON 値を指定した型に変換できない場合
	/// @see JSON::get() 数値変換の規則
	template <class Type>
	[[nodiscard]]
	Type FromJSON(const JSON& json);

	////////////////////////////////////////////////////////////////
	//
	//	FromJSONOr
	//
	////////////////////////////////////////////////////////////////

	/// @brief JSON 値を指定した型に変換します。
	/// @tparam Type 変換先の型
	/// @param json JSON 値
	/// @param defaultValue 既定値（右辺値）。変換に失敗したときだけムーブされることがあります。
	/// @return 変換した値。変換できない場合は `defaultValue`
	/// @see JSON::get() 数値変換の規則
	template <class Type>
		requires (not std::is_reference_v<Type>)
	[[nodiscard]]
	Type FromJSONOr(const JSON& json, Type&& defaultValue);

	/// @brief JSON 値を指定した型に変換します。
	/// @tparam Type 変換先の型
	/// @param json JSON 値
	/// @param defaultValue 既定値
	/// @return 変換した値。変換できない場合は `defaultValue` のコピー
	/// @see JSON::get() 数値変換の規則
	template <class Type>
	[[nodiscard]]
	Type FromJSONOr(const JSON& json, const Type& defaultValue);

	////////////////////////////////////////////////////////////////
	//
	//	FromJSONOpt
	//
	////////////////////////////////////////////////////////////////

	/// @brief JSON 値を指定した型に変換し、成否を Optional で返します。
	/// @tparam Type 変換先の型
	/// @param json 変換する JSON 値
	/// @return 変換した値。変換できない場合は `none`
	/// @see JSON::get() 数値変換の規則
	template <class Type>
	[[nodiscard]]
	Optional<Type> FromJSONOpt(const JSON& json);

	inline namespace Literals
	{
		inline namespace JSONLiterals
		{
			////////////////////////////////////////////////////////////////
			//
			//	_json
			//
			////////////////////////////////////////////////////////////////

			/// @brief JSON 文字列リテラルをパースして JSON オブジェクトを作成します。
			/// @param str JSON 文字列リテラル
			/// @param length JSON 文字列リテラルの長さ
			/// @return JSON オブジェクト
			[[nodiscard]]
			JSON operator ""_json(const char* str, size_t length);

			/// @brief JSON 文字列リテラルをパースして JSON オブジェクトを作成します。
			/// @param str JSON 文字列リテラル
			/// @param length JSON 文字列リテラルの長さ
			/// @return JSON オブジェクト
			[[nodiscard]]
			JSON operator ""_json(const char32_t* str, size_t length);
		}
	}
}

////////////////////////////////////////////////////////////////
//
//	JSONSerializer
//
////////////////////////////////////////////////////////////////

# define JSONSerializer nlohmann::adl_serializer 

template <size_t N>
struct JSONSerializer<s3d::char32[N]>
{
	static void to_json(s3d::JSON::json_base& j, const s3d::char32(&value)[N])
	{
		j = s3d::JSON::json_base(s3d::Unicode::ToUTF8(value));
	}
};

template <>
struct JSONSerializer<s3d::StringView>
{
	static void to_json(s3d::JSON::json_base& j, const s3d::StringView& value);
};

template <>
struct JSONSerializer<s3d::String>
{
	static void to_json(s3d::JSON::json_base& j, const s3d::String& value);

	static void from_json(const s3d::JSON::json_base& j, s3d::String& value);
};

template <>
struct JSONSerializer<std::u32string_view>
{
	static void to_json(s3d::JSON::json_base& j, std::u32string_view value);
};

template <>
struct JSONSerializer<std::u32string>
{
	static void to_json(s3d::JSON::json_base& j, const std::u32string& value);
	static void from_json(const s3d::JSON::json_base& j, std::u32string& value);
};

template <>
struct JSONSerializer<const s3d::char32*>
{
	static void to_json(s3d::JSON::json_base& j, const s3d::char32* value);
};

template <>
struct JSONSerializer<s3d::char32*> : JSONSerializer<const s3d::char32*> {};

# include "detail/JSON.ipp"
