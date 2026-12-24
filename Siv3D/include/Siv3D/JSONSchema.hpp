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
# include "JSON.hpp"
# include "Result.hpp"

namespace s3d
{
	/// @brief JSON スキーマを準備できなかった理由
	enum class JSONSchemaErrorCode : uint8
	{
		/// @brief ファイルの読み込みまたは JSON の解析に失敗した
		LoadFailed,

		/// @brief スキーマの値や構造が不正
		InvalidSchema,

		/// @brief 対応していないスキーマの版
		UnsupportedVersion,

		/// @brief 参照先のスキーマが見つからない
		UnresolvedReference,

		/// @brief 正規表現の不備などにより検証器を構築できなかった
		CompilationFailed,
	};

	/// @brief JSON スキーマの準備に失敗した理由と位置
	struct JSONSchemaError
	{
		/// @brief 失敗の種類
		JSONSchemaErrorCode code = JSONSchemaErrorCode::InvalidSchema;

		/// @brief 失敗理由の説明
		String description;

		/// @brief Load() で指定したファイルのパス。Compile() の場合は空文字列
		FilePath path;

		/// @brief 問題箇所の JSON Pointer、または解決できなかった参照先の URI。位置が不明な場合は none
		Optional<String> schemaLocation;

		/// @brief 位置と理由をまとめた表示用の文字列を返します。
		[[nodiscard]]
		String message() const;

		friend void Formatter(FormatData& formatData, const JSONSchemaError& error);
	};

	/// @brief JSON データの検証に失敗した理由
	enum class JSONValidationErrorCode : uint8
	{
		/// @brief スキーマの制約に違反した
		ConstraintViolation,

		/// @brief JSON で表せない値が含まれていた
		InvalidInput,

		/// @brief 検証処理を完了できなかった
		ValidationFailed,
	};

	/// @brief JSON の検証で得た 1 件の診断。入力やスキーマの破棄後も内容を参照できます。
	struct JSONValidationError
	{
		/// @brief 失敗の種類
		JSONValidationErrorCode code = JSONValidationErrorCode::ConstraintViolation;

		/// @brief 入力内の位置を示す JSON Pointer。ルートは空文字列、必須キーの欠落時はその親の位置
		String instanceLocation;

		/// @brief 制約のキーワード（例 minimum）。制約違反以外では空文字列
		String keyword;

		/// @brief 失敗理由の説明
		String description;

		/// @brief $ref などをたどった評価経路。取得できない場合は none
		Optional<String> evaluationPath;

		/// @brief 参照先で評価した制約の URI。取得できない場合は none
		Optional<String> schemaLocation;

		/// @brief anyOf などの複合制約で得た診断の内訳
		Array<JSONValidationError> details;

		/// @brief 位置、キーワード、理由をまとめた表示用の文字列を返します。
		/// @remark Print << error でも同じ内容を表示できます。
		[[nodiscard]]
		String message() const;

		/// @brief 診断の位置にある値を現在の入力から取得します。
		/// @param data 検証した JSON データ
		/// @return 読み取り専用の参照を保持する JSON。位置が存在しない場合は none。値が null の場合は JSON の null
		/// @remark 入力の破棄や編集で参照が無効になることがあります。編集前の値を残す場合は clone() を使用します。
		/// @remark 同じ位置を繰り返し参照したり編集したりするには、`const JSONPointer path{ error.instanceLocation };` を作成し、`data.find(path)` を使います。
		[[nodiscard]]
		Optional<JSON> findInstance(const JSON& data SIV3D_LIFETIMEBOUND) const;

		Optional<JSON> findInstance(const JSON&&) const = delete;

		friend void Formatter(FormatData& formatData, const JSONValidationError& error);
	};

	/// @brief JSON の検証で複数の診断を収集するときの設定
	struct JSONValidationOptions
	{
		/// @brief 保持する最上位の診断の最大件数（0 は無制限）。内訳の件数や検証量は制限しません。
		size_t maxErrors = 0;
	};

	/// @brief JSON の検証結果と収集した診断
	struct JSONValidationReport
	{
		/// @brief 検証器から通知された順の診断。ファイル内の順序と異なる場合があります。
		Array<JSONValidationError> errors;

		/// @brief 件数の上限を超え、保存しなかった診断がある場合は true
		bool truncated = false;

		/// @brief 検証に成功したかを返します。
		/// @return 診断が 1 件もない場合は true、それ以外の場合は false
		[[nodiscard]]
		bool isValid() const noexcept;
	};

	////////////////////////////////////////////////////////////////
	//
	//	JSONSchema
	//
	////////////////////////////////////////////////////////////////

	/// @brief 複数の JSON データの検証に使い回せる JSON スキーマ
	/// @remark コピー間で準備済みのスキーマを共有します。元の JSON の変更は反映されません。
	/// @code
	/// const auto schema = JSONSchema::Load(U"stage.schema.json");
	/// if (!schema) { throw Error{ schema.error().message() }; }
	/// const JSON stage = JSON::Load(U"stage.json", AllowExceptions::Yes);
	/// if (const auto result = schema->validate(stage); !result)
	/// {
	///     Print << result.error();
	/// }
	/// @endcode
	class JSONSchema
	{
	public:

		/// @brief 準備済みのスキーマを共有します。
		JSONSchema(const JSONSchema&) noexcept = default;

		JSONSchema& operator =(const JSONSchema&) noexcept = default;

		/// @brief JSON ファイルからスキーマを準備します。
		/// @param path スキーマファイルのパス
		/// @return 準備したスキーマ。失敗時はパスと理由を含むエラー
		/// @see Compile() で対応するスキーマの版と制約を確認できます。
		[[nodiscard]]
		static Result<JSONSchema, JSONSchemaError> Load(FilePathView path);

		/// @brief JSON からスキーマを準備します。
		/// @param schema スキーマを表すオブジェクトまたは真偽値
		/// @return 準備したスキーマ。失敗時は理由と特定できた位置を含むエラー
		/// @remark Draft 7 と 2020-12 に対応し、$schema の省略時は Draft 7 として扱います。
		/// @remark 外部ファイルや URL は取得しません。format、contentEncoding、contentMediaType は注釈として扱い、default で入力を補いません。
		[[nodiscard]]
		static Result<JSONSchema, JSONSchemaError> Compile(const JSON& schema);

		/// @brief 入力を変更せずに JSON データを検証します。
		/// @param data 検証する JSON データ
		/// @return 成功時は値なし。違反があれば最初の診断とその内訳、検証処理が失敗した場合はそのエラー
		/// @remark 入力全体を検証用に一度変換します。Invalid、バイナリ、非有限数、不正な UTF-8 を含む入力は検証前にエラーになります。
		/// @remark 複数の違反を調べるときは validateAll() だけを呼ぶと、変換と検証を 1 回で済ませられます。
		[[nodiscard]]
		Result<void, JSONValidationError> validate(const JSON& data) const;

		/// @brief 入力を変更せずに JSON データを検証し、複数の診断を収集します。
		/// @param data 検証する JSON データ
		/// @param options 診断の件数制限
		/// @return 成否と診断をまとめた検証結果
		/// @remark 検証処理自体が途中で失敗すると、最後に ValidationFailed を記録します。上限に達しているときは最後の 1 件を置き換えます。
		/// @see validate()
		[[nodiscard]]
		JSONValidationReport validateAll(const JSON& data, const JSONValidationOptions& options = {}) const;

		/// @brief 出力先の配列の容量を再利用して検証結果を上書きします。
		/// @param data 検証する JSON データ
		/// @param report 検証結果の出力先
		/// @param options 診断の件数制限
		void validateAll(const JSON& data, JSONValidationReport& report, const JSONValidationOptions& options = {}) const;

	private:

		struct Impl;

		explicit JSONSchema(std::shared_ptr<const Impl> impl) noexcept;

		std::shared_ptr<const Impl> m_impl;
	};
}
