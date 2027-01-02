//--------------------------------------------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//	Permission is hereby granted, free of charge, to any person obtaining a copy
//	of this software and associated documentation files(the "Software"), to deal
//	in the Software without restriction, including without limitation the rights
//	to use, copy, modify, merge, publish, distribute, sublicense, and / or sell
//	copies of the Software, and to permit persons to whom the Software is
//	furnished to do so, subject to the following conditions :
//	
//	The above copyright notice and this permission notice shall be included in
//	all copies or substantial portions of the Software.
//	
//	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
//	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//	THE SOFTWARE.
//
//--------------------------------------------------------------------------------

# pragma once 
# define SIV3D_INCLUDED

// 機能名や用途で検索し、各ヘッダの宣言と使用例を参照してください。
// コメントアウトしたインクルードは将来のヘッダの配置候補です。

////////////////////////////////////////////////////////////////
//
//	基本機能
//
////////////////////////////////////////////////////////////////

// バージョンとビルド環境
# include <Siv3D/Version.hpp> // Siv3D のバージョン番号と文字列
# include <Siv3D/Platform.hpp> // OS・コンパイラ・CPU の判定マクロ
# include <Siv3D/CompilerVersion.hpp> // MSVC と標準ライブラリのバージョン要件を検査

// 基本型とコンセプト
# include <Siv3D/Types.hpp> // 固定幅整数や文字の型（int32・uint64・char32 など）
# include <Siv3D/Byte.hpp> // 1 バイトのデータと整数・16 進表記への変換
# include <Siv3D/Endian.hpp> // バイト順の反転（SwapEndian）
# include <Siv3D/Concepts.hpp> // 型の性質や対応する演算を表すコンセプト
# include <Siv3D/RangeConcepts.hpp> // コンテナや範囲に関するコンセプト

// 引数の用途を区別する型
# include <Siv3D/YesNo.hpp> // 用途ごとに型を分ける Yes/No 引数
# include <Siv3D/PredefinedYesNo.hpp> // 定義済みの Yes/No 引数（StartImmediately・Recursive など）
# include <Siv3D/NamedParameter.hpp> // 名前付き引数の定義
# include <Siv3D/PredefinedNamedParameter.hpp> // 定義済みの名前付き引数（Arg::center・Arg::reserve など）

// 値の比較と範囲判定
# include <Siv3D/Utility.hpp> // 最小値・最大値・範囲制限と判定（Min・Max・Clamp・InRange）
# include <Siv3D/MinMax.hpp> // 2 つの値の最小値と最大値の組
# include <Siv3D/ListUtility.hpp> // 初期化リストに対する Min・Max・MinMax

// メモリとリソース管理
# include <Siv3D/Memory.hpp> // メモリの確保・再確保・解放
# include <Siv3D/AlignedAllocator.hpp> // アライメントを指定できるアロケータ
# include <Siv3D/NonNull.hpp> // nullptr でないポインタを表すラッパー
# include <Siv3D/FunctionRef.hpp> // 関数やラムダを所有せずに参照
# include <Siv3D/ScopeExit.hpp> // スコープを抜けるときに処理を実行
# include <Siv3D/UniqueResource.hpp> // リソースを単独で所有し、破棄時に解放

// 例外と診断
# include <Siv3D/Error.hpp> // エラーメッセージと発生位置を持つ例外
# include <Siv3D/Error/InternalEngineError.hpp> // エンジン内部のエラーを表す例外
# include <Siv3D/Demangle.hpp> // C++ のシンボル名をデマングル

////////////////////////////////////////////////////////////////
//
//	データ構造とアルゴリズム
//
////////////////////////////////////////////////////////////////

// 値の有無と処理結果
# include <Siv3D/Optional.hpp> // 値または無効値を表す型（none・unspecified）
# include <Siv3D/Result.hpp> // 成功時の値またはエラーを表す型（Result・Unexpected）

// 配列とグリッド
# include <Siv3D/Array.hpp> // 動的配列と要素の検索・変換・並べ替え
# include <Siv3D/ArrayAlgorithm.hpp> // 順序を保った重複の除去（stable_unique）
# include <Siv3D/ArrayRandom.hpp> // 配列からのランダムな抽出とシャッフル
# include <Siv3D/ArrayParallel.hpp> // 配列の並列処理（parallel_each・parallel_map など）
# include <Siv3D/Grid.hpp> // 行と列で要素を管理する 2 次元配列
# include <Siv3D/GridRectOps.hpp> // Grid の矩形領域の塗りつぶし・切り出し（fill・subgrid）
# include <Siv3D/GridConnectivity.hpp> // セルの連結に使う 4 近傍・8 近傍

// 連想コンテナ
# include <Siv3D/HashMap.hpp> // キーから値を検索するハッシュマップ（別名 HashTable）
# include <Siv3D/HashSet.hpp> // ハッシュで重複のない要素を管理する集合
# include <Siv3D/StringHashAndEqual.hpp> // 文字列キーのハッシュと等価判定（StringHash・StringEqual）
# include <Siv3D/BTreeMap.hpp> // キー順に走査できる B 木のマップ
# include <Siv3D/BTreeSet.hpp> // キー順に走査できる B 木の集合

// 空間検索と集合の管理
# include <Siv3D/KDTree.hpp> // k 近傍探索・半径内の点の検索
# include <Siv3D/Morton.hpp> // 2D・3D 座標とモートン順序の相互変換
# include <Siv3D/DisjointSet.hpp> // 集合の統合と同じ集合に属するかの判定（Union-Find）

// レンジと反復
# include <Siv3D/Indexed.hpp> // インデックスと要素を同時に列挙
# include <Siv3D/Zip.hpp> // 2 つの範囲を同時に走査
# include <Siv3D/Step.hpp> // 整数の列挙（step・step_backward・両端を含む Range）
# include <Siv3D/Step2D.hpp> // 2 次元の格子座標を列挙（step）
# include <Siv3D/Step3D.hpp> // 3 次元の格子座標を列挙（step）

////////////////////////////////////////////////////////////////
//
//	文字と文字列
//
////////////////////////////////////////////////////////////////

// 文字と文字列の操作
# include <Siv3D/Char.hpp> // 英数字・空白・ひらがな・漢字などの判定と英字の大小変換
# include <Siv3D/LetterCase.hpp> // アルファベットの大文字・小文字の指定
# include <Siv3D/StringView.hpp> // UTF-32 文字列を所有せずに参照（FilePathView・_sv）
# include <Siv3D/String.hpp> // UTF-32 文字列の保持と編集（FilePath・_s）
# include <Siv3D/StringAlgorithm.hpp> // String の検索・抽出・変換
# include <Siv3D/StringViewAlgorithm.hpp> // StringView の検索・抽出・変換
# include <Siv3D/StringRandom.hpp> // String の文字のランダムな選択とシャッフル
# include <Siv3D/StringViewRandom.hpp> // StringView の文字のランダムな選択とシャッフル
# include <Siv3D/TextBoundary.hpp> // 書記素の範囲と改行候補・日本語の禁則処理（Unicode::GraphemeRanges・LineBreaks）
# include <Siv3D/BudouX.hpp> // 日本語の文節の推定と文節を優先する改行候補
# include <Siv3D/NaturalSort.hpp> // 数字を含む文字列の自然順比較（NaturalSortCompare・NaturalSortLess）

// 正規表現
# include <Siv3D/RegExp.hpp> // 正規表現による照合・検索・置換
# include <Siv3D/MatchResults.hpp> // 一致した文字列とキャプチャグループ

// 文字コードとエンコード
# include <Siv3D/Unicode.hpp> // UTF-8・UTF-16・UTF-32 などの文字コード変換
# include <Siv3D/UnicodeConverter.hpp> // UTF-8・UTF-16 と UTF-32 の逐次変換
# include <Siv3D/UnicodeDecodeStatus.hpp> // 文字の確定・追加入力の待機・不正な入力を区別
# include <Siv3D/Base64Value.hpp> // Base64 のエンコードとデコード
# include <Siv3D/PercentEncode.hpp> // URL などに使うパーセントエンコード
# include <Siv3D/Obfuscation.hpp> // 実行ファイル内の文字列の難読化（SIV3D_OBFUSCATE）

// 値の文字列化
# include <Siv3D/Format.hpp> // 複数の値をまとめて文字列に変換
# include <Siv3D/FormatUtility.hpp> // 桁埋めとデータサイズの表示（Pad・FormatDataSize）
# include <Siv3D/ThousandSeparate.hpp> // 数値の 3 桁ごとの区切り
# include <Siv3D/BoolToString.hpp> // 真偽値を文字列に変換（ToString）
# include <Siv3D/IntToString.hpp> // 基数を指定して整数を文字列に変換
# include <Siv3D/FloatToString.hpp> // 小数点以下の桁数を指定して浮動小数点数を文字列に変換
# include <Siv3D/IntFormatter.hpp> // 整数の 10 進表記をバッファに格納
# include <Siv3D/FloatFormatter.hpp> // 浮動小数点数の表記をバッファに格納

// Format の拡張
# include <Siv3D/Formatter.hpp> // 独自の型の文字列化を定義する関数
# include <Siv3D/FormatData.hpp> // Formatter が書き込む文字列バッファ
# include <Siv3D/EscapedFormatter.hpp> // 文字や文字列をエスケープして整形
# include <Siv3D/RangeFormatter.hpp> // 範囲の要素を列挙して整形
# include <Siv3D/TupleFormatter.hpp> // タプルとペアの整形
# include <Siv3D/MapFormatter.hpp> // 集合とマップの整形

// 書式文字列
# include <Siv3D/FormatLiteral.hpp> // 書式指定による文字列整形を集約（Fmt・_fmt）
# include <Siv3D/FormatLiteralObject.hpp> // 書式文字列を受け取る Fmt とリテラル _fmt
# include <Siv3D/FmtHelper.hpp> // fmt の書式指定の解析と文字列・列の整形補助
# include <Siv3D/FmtExtension.hpp> // String・StringView などの fmt 対応
# include <Siv3D/FmtOptional.hpp> // Optional の fmt 対応

// 文字列のパース
# include <Siv3D/Parse.hpp> // 文字列を指定の型に変換（Parse・ParseOr・ParseOpt・ParseResult）
# include <Siv3D/Error/ParseError.hpp> // 文字列の解析に失敗したときの例外
# include <Siv3D/ParseErrorReason.hpp> // パースの失敗理由
# include <Siv3D/ParseBool.hpp> // true・false を真偽値に変換
# include <Siv3D/ParseBoolExtended.hpp> // Yes/No・On/Off・1/0 なども真偽値に変換
# include <Siv3D/ParseInt.hpp> // 基数を指定して整数に変換
# include <Siv3D/ParseFloat.hpp> // 浮動小数点数に変換

////////////////////////////////////////////////////////////////
//
//	数値と数学
//
////////////////////////////////////////////////////////////////

// 数値の性質と数値型
# include <Siv3D/Number.hpp> // 数値の表現範囲・無限大・NaN と有限性の判定
# include <Siv3D/Int128.hpp> // 符号付き・符号なし 128 ビット整数
# include <Siv3D/BigInt.hpp> // 多倍長整数
# include <Siv3D/BigFloat.hpp> // 多倍長浮動小数点数
# include <Siv3D/HalfFloat.hpp> // 半精度浮動小数点数
# include <Siv3D/CommonFloat.hpp> // 異なる数値型の計算に使う共通の浮動小数点数型

// 数学関数と数値計算
# include <Siv3D/MathConstants.hpp> // 円周率などの数学定数（Math::Pi）と度からラジアンへの変換（_deg）
# include <Siv3D/SinCosResult.hpp> // 正弦と余弦をまとめた計算結果
# include <Siv3D/Math.hpp> // 三角関数・指数・対数・丸めなどの数学関数
# include <Siv3D/FastMath.hpp> // 正弦・余弦・逆平方根の高速近似
# include <Siv3D/QuarterArcTable.hpp> // 4 分の 1 円弧上の単位ベクトル表
# include <Siv3D/KahanSummation.hpp> // 丸め誤差を補正しながら加算
# include <Siv3D/IsPrime.hpp> // 素数判定（Math::IsPrime）
//# include <Siv3D/Statistics.hpp>

// 数式の評価と方程式
# include <Siv3D/MathParser.hpp> // 文字列で与えた数式の解析と評価
# include <Siv3D/PolynomialSolver.hpp> // 1 次・2 次・3 次方程式の実数解を計算
# include <Siv3D/PolynomialRoots.hpp> // 多項式方程式の実数解を格納

// SIMD
# include <Siv3D/SIMD.hpp> // CPU に応じた SIMD 組み込み関数の読み込み
# include <Siv3D/SIMDMath.hpp> // SIMD 演算用の型（aligned_float4）
# include <Siv3D/SimdFloat4.hpp> // SIMD 演算に対応した 4 要素の浮動小数点ベクトル

////////////////////////////////////////////////////////////////
//
//	乱数とノイズ
//
////////////////////////////////////////////////////////////////

// 乱数生成器と確率分布
# include <Siv3D/Random.hpp> // 乱数と確率に基づく真偽値の生成・シードの再設定（RandomBool・Reseed）
# include <Siv3D/PRNG.hpp> // 擬似乱数生成器（PCG64 など）
# include <Siv3D/HardwareRNG.hpp> // ハードウェアに基づく非決定的な乱数生成器
# include <Siv3D/Distribution.hpp> // 一様分布・正規分布・ベルヌーイ分布
# include <Siv3D/DiscreteDistribution.hpp> // 重みに応じてインデックスを選ぶ離散分布

// 選択と並べ替え
# include <Siv3D/Choice.hpp> // 範囲やリストから 1 要素をランダムに選択
# include <Siv3D/Sample.hpp> // 指定した個数の要素をランダムに抽出
# include <Siv3D/Shuffle.hpp> // 要素の順序をランダムに並べ替え

// ランダムな値の生成
# include <Siv3D/RandomDuration.hpp> // ランダムな時間間隔
# include <Siv3D/RandomAngle.hpp> // ランダムな角度（ラジアン）
# include <Siv3D/RandomPoint.hpp> // 指定範囲内のランダムな整数座標
# include <Siv3D/RandomVec2.hpp> // ランダムな 2 次元ベクトルや図形内の点
# include <Siv3D/RandomVec3.hpp> // ランダムな 3 次元ベクトルや立体の内部・表面の点
# include <Siv3D/RandomVec4.hpp> // 各成分の範囲を指定したランダムな 4 次元ベクトル
# include <Siv3D/RandomColor.hpp> // ランダムな色の生成（RandomColor・RandomColorF・RandomHSV）

// ノイズと点の分布
# include <Siv3D/PerlinNoise.hpp> // パーリンノイズの生成
# include <Siv3D/PoissonDiskSampler2D.hpp> // 最小間隔を保つポアソンディスクサンプリング

////////////////////////////////////////////////////////////////
//
//	日時・時間・計測
//
////////////////////////////////////////////////////////////////

// 日付と時刻
# include <Siv3D/Date.hpp> // 日付の取得・日数の計算
# include <Siv3D/DateTime.hpp> // 日付と時刻の取得・計算
# include <Siv3D/DayOfWeek.hpp> // 曜日
# include <Siv3D/Time.hpp> // アプリやシステムの起動からの経過時間・UNIX 時間

// 時間の単位と周波数
# include <Siv3D/Duration.hpp> // 日・時・分・秒などの時間型と単位変換（DurationCast）
# include <Siv3D/Hertz.hpp> // 周波数と周期の変換（_Hz）

// 経過時間とカウントダウン
# include <Siv3D/FixedStepClock.hpp> // 固定刻みの更新回数と描画補間、更新上限を超えた時間
# include <Siv3D/Stopwatch.hpp> // シーンの経過時間、ポーズ中も進む AppStopwatch、フレーム内の処理時間を測る RealtimeStopwatch
# include <Siv3D/Timer.hpp> // シーン・アプリ・実時間でのカウントダウン（Timer・AppTimer・RealtimeTimer）
# include <Siv3D/ISteadyClock.hpp> // 独自の時計から時刻を取得するためのインタフェース

// フレーム統計と処理時間の計測
# include <Siv3D/Profiler.hpp> // フレームレート・描画統計・GPU メモリ使用状況の取得
# include <Siv3D/FrameMetrics.hpp> // フレームごとの描画回数・三角形数・CPU 時間
# include <Siv3D/GPUMemoryInfo.hpp> // GPU メモリの使用量と予算の目安
# include <Siv3D/MillisecClock.hpp> // 経過ミリ秒の計測と出力
# include <Siv3D/MicrosecClock.hpp> // 経過マイクロ秒の計測と出力
# include <Siv3D/HardwareTickClock.hpp> // ハードウェアカウンターの経過ティック数を計測（ticks）

////////////////////////////////////////////////////////////////
//
//	アニメーション
//
////////////////////////////////////////////////////////////////

// 補間と追従
# include <Siv3D/Interpolation.hpp> // 角度差・補間・追従（Math::DeltaAngle・Lerp・Map・MoveTowards・Damp など）
# include <Siv3D/Smooth.hpp> // 現在値と速度を更新しながら目標に滑らかに追従（SmoothVec2 など）

// 進捗と時間変化
# include <Siv3D/Easing.hpp> // 加速・減速などのイージング関数（EaseInOutSine など）
//# include <Siv3D/EasingAB.hpp>
# include <Siv3D/Transition.hpp> // 入力に応じて 0 と 1 の間を往復する進捗
# include <Siv3D/Timing.hpp> // 経過時間から進捗やフェードの強さを計算
# include <Siv3D/KeyframeTrack.hpp> // キーフレーム間を補間して指定時刻の値を取得
# include <Siv3D/Periodic.hpp> // 周期や周波数に応じた波形の値を取得（Periodic::Sine0_1 など）

////////////////////////////////////////////////////////////////
//
//	並列処理とプロセス
//
////////////////////////////////////////////////////////////////

// スレッドと非同期処理
# include <Siv3D/Threading.hpp> // 同時に実行できるスレッド数の目安
# include <Siv3D/AsyncTask.hpp> // 非同期処理の開始と結果の取得（Async）
# include <Siv3D/AsyncTaskStatus.hpp> // タスクの実行状態

// 子プロセスとパイプ
# include <Siv3D/ChildProcess.hpp> // 外部プログラムの起動・終了待ち・標準入出力
# include <Siv3D/ChildProcessPipe.hpp> // 子プロセスの標準出力の読み取り（ReadStdOut）・標準入力への書き込み（WriteStdIn）

////////////////////////////////////////////////////////////////
//
//	ファイルとバイナリデータ
//
////////////////////////////////////////////////////////////////

// ファイルシステムとリソース
# include <Siv3D/FileSystem.hpp> // パス操作・ディレクトリの列挙・ファイルのコピーや削除
# include <Siv3D/SpecialFolder.hpp> // デスクトップやドキュメントなどの特殊フォルダ
# include <Siv3D/FileCopyOption.hpp> // コピー先に同名ファイルがある場合の動作
# include <Siv3D/Resource.hpp> // リソースファイルの一覧とパスの取得

// ディレクトリの監視
# include <Siv3D/DirectoryWatcher.hpp> // ディレクトリ内のファイル変更を監視
# include <Siv3D/FileChange.hpp> // 変更のあったファイルのパスと変更内容
# include <Siv3D/FileChangeAction.hpp> // ファイルの追加・削除・更新の区別

// バイナリ入出力
# include <Siv3D/IReader.hpp> // バイナリ読み込みの共通インタフェース
# include <Siv3D/IWriter.hpp> // バイナリ書き込みの共通インタフェース
# include <Siv3D/BinaryIOValue.hpp> // バイナリとして読み書きできる値のコンセプト
# include <Siv3D/BinaryFileReader.hpp> // バイナリファイルの読み込み
# include <Siv3D/BinaryFileWriter.hpp> // バイナリファイルの書き込み
# include <Siv3D/FileWriteMode.hpp> // ファイルの上書き・追記の指定

// メモリ上のバイナリデータ
# include <Siv3D/Blob.hpp> // 可変長のバイト列の保持・読み書き
# include <Siv3D/MemoryReader.hpp> // 所有するバイト列からの読み込み
# include <Siv3D/MemoryViewReader.hpp> // 外部のメモリを所有せずに読み込み
# include <Siv3D/MemoryWriter.hpp> // メモリへのバイナリ書き込み

// メモリマップトファイル
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp> // 読み取り専用のファイルとメモリマップを所有
# include <Siv3D/MappedMemoryView.hpp> // マップされたメモリの読み取り専用ビュー
# include <Siv3D/MemoryMappedFile.hpp> // 読み書き可能なファイルとメモリマップを所有
# include <Siv3D/MutableMappedMemoryView.hpp> // マップされたメモリの書き込み可能なビュー

// ハッシュと暗号
# include <Siv3D/Hash.hpp> // ハッシュ値の計算と合成（Hash・BitwiseHash・MixHash）
# include <Siv3D/MD5Value.hpp> // データやファイルの MD5 ハッシュ値
//# include <Siv3D/Crypto.hpp>

// データ圧縮とアーカイブ
# include <Siv3D/Compression.hpp> // Zstandard によるデータやファイルの圧縮・展開
# include <Siv3D/Zlib.hpp> // zlib 形式の圧縮・展開
# include <Siv3D/ZIPTypes.hpp> // ZIP の項目情報・設定・エラー
# include <Siv3D/ZIPReader.hpp> // パスワード付き ZIP の読み込み・展開
# include <Siv3D/ZIPWriter.hpp> // ZIP の新規作成・AES-256 暗号化
//# include <Siv3D/FileArchive.hpp>
//# include <Siv3D/ArchivedFileReader.hpp>

////////////////////////////////////////////////////////////////
//
//	テキストと構造化データ
//
////////////////////////////////////////////////////////////////

// テキストファイル
# include <Siv3D/TextFileReader.hpp> // テキストの行単位・一括読み込み（readLine・readAll）
# include <Siv3D/TextFileWriter.hpp> // テキストの書き込み・追記
# include <Siv3D/TextEncoding.hpp> // 文字エンコーディングと BOM の有無

// JSON
# include <Siv3D/JSON.hpp> // JSON の読み込み・要素の参照と編集・保存
# include <Siv3D/JSONValueType.hpp> // JSON 値の型
# include <Siv3D/JSONIterator.hpp> // キーと値を取得しながら子要素を走査
# include <Siv3D/JSONSerialization.hpp> // Siv3D の型と JSON の相互変換
# include <Siv3D/JSONPointer.hpp> // JSON 内の位置を示すパスの作成・解析（JSON Pointer）
# include <Siv3D/JSONSchema.hpp> // JSON スキーマの読み込み・データの検証とエラーの取得

// INI
# include <Siv3D/INI.hpp> // セクションとキーで管理する設定ファイルの読み書き
# include <Siv3D/INISection.hpp> // セクションとそのプロパティ
# include <Siv3D/INIItem.hpp> // プロパティの値とセクション内の順序
# include <Siv3D/INIReadOptions.hpp> // INI の読み込み設定
# include <Siv3D/INIDuplicatePolicy.hpp> // 重複するセクションやキーの扱い
# include <Siv3D/INIWriteOptions.hpp> // INI の書き出し設定
# include <Siv3D/INIParseErrorCode.hpp> // INI のパースエラーの種類
# include <Siv3D/INIParseErrorReason.hpp> // INI のパースエラーの詳細と発生位置

// CSV
# include <Siv3D/CSV.hpp> // CSV 形式の表データの読み書き・編集
# include <Siv3D/CSVReadOptions.hpp> // CSV の読み込み設定
# include <Siv3D/CSVWriteOptions.hpp> // CSV の書き出し設定
# include <Siv3D/CSVParseErrorCode.hpp> // CSV のパースエラーの種類
# include <Siv3D/CSVParseErrorReason.hpp> // CSV のパースエラーの詳細と行・列の位置

// TOML
# include <Siv3D/TOML.hpp> // TOML 文書の読み込みと値の参照
# include <Siv3D/TOMLValueType.hpp> // TOML 値の型
# include <Siv3D/TOMLParseErrorReason.hpp> // TOML のパースエラーの位置とヒント

// XML
# include <Siv3D/XML.hpp> // XML 文書の読み込み・参照・保存
# include <Siv3D/XMLElement.hpp> // XML 要素の検索・走査と値の型変換
# include <Siv3D/XMLAttribute.hpp> // XML 属性の参照と値の型変換
# include <Siv3D/XMLNode.hpp> // テキストやコメントを含む XML ノードと走査範囲
# include <Siv3D/XMLNodeType.hpp> // XML ノードの種類
# include <Siv3D/XMLReadOptions.hpp> // XML の入力サイズ・深さ・ノード数の上限
# include <Siv3D/XMLParseErrorCode.hpp> // XML の読み込みエラーの種類
# include <Siv3D/XMLParseErrorReason.hpp> // XML の読み込みエラーの理由と発生位置

// HTML
//# include <Siv3D/HTMLWriter.hpp>

// GeoJSON
# include <Siv3D/GeoJSON.hpp> // GeoJSON の読み込み・地物の参照と 2D 図形への変換

////////////////////////////////////////////////////////////////
//
//	座標とベクトル
//
////////////////////////////////////////////////////////////////

// 点・サイズ・ベクトル
# include <Siv3D/PointsAndVectors.hpp> // 整数座標と浮動小数点ベクトルの型を集約
# include <Siv3D/Point.hpp> // 2 次元の整数座標とサイズ（Size）
# include <Siv3D/Point3D.hpp> // 3 次元の整数座標とサイズ（Size3D） [ToDo]
# include <Siv3D/Vector2D.hpp> // 2 次元ベクトル（Vec2・Float2・SizeF）
# include <Siv3D/Vector3D.hpp> // 3 次元ベクトル（Vec3・Float3・Size3DF） [ToDo]
# include <Siv3D/Vector4D.hpp> // 4 次元ベクトル（Vec4・Float4） [ToDo]
# include <Siv3D/Anchor.hpp> // 図形や文字を配置する 9 通りの基準位置（Anchor::Center など）

// 極座標・円柱座標・球面座標
# include <Siv3D/Circular.hpp> // 半径と角度で表す 2 次元の極座標
# include <Siv3D/OffsetCircular.hpp> // 中心を指定できる 2 次元の極座標
# include <Siv3D/Cylindrical.hpp> // Y 軸からの距離・方位角・高さで表す円柱座標
# include <Siv3D/Spherical.hpp> // 原点からの距離・極角・方位角で表す球面座標

// 行列と回転
# include <Siv3D/Mat3x2.hpp> // 2D の平行移動・拡大縮小・回転などのアフィン変換
# include <Siv3D/Mat3x3.hpp> // 四角形への変形などに使う 2D の射影変換
# include <Siv3D/Mat4x4.hpp> // 3D の座標変換を表す 4×4 行列
# include <Siv3D/Quaternion.hpp> // 3D の回転を表すクォータニオン

////////////////////////////////////////////////////////////////
//
//	色と模様
//
////////////////////////////////////////////////////////////////

// 色表現とパレット
# include <Siv3D/Colors.hpp> // Color・ColorF・HSV・OKLab と色定数を集約
# include <Siv3D/Color.hpp> // 各成分を 8 ビット整数で表す RGBA カラー
# include <Siv3D/ColorF.hpp> // 各成分を double で表す RGBA カラー
# include <Siv3D/HSV.hpp> // 色相・彩度・明度とアルファ値で表す色
# include <Siv3D/OKLab.hpp> // 知覚的な明度を使った色の補間・色差の計算・OKLCH による配色
# include <Siv3D/Palette.hpp> // sRGB とリニア色空間の色定数（Palette・Linear::Palette）

// カラーマップ
# include <Siv3D/Colormap.hpp> // 値を範囲内の位置に応じた色に変換
# include <Siv3D/ColormapType.hpp> // カラーマップの種類（Turbo・Viridis など）

// 図形の塗りつぶしや枠に使う模様
# include <Siv3D/Pattern/PatternParameters.hpp> // 模様の座標変換や背景色などの描画パラメータ
# include <Siv3D/Pattern/PatternType.hpp> // 描画する模様の種類
# include <Siv3D/Pattern/LinearGradient.hpp> // 始点から終点へ 2 色が変化する線形グラデーション
# include <Siv3D/Pattern/RadialGradient.hpp> // 中心から外側へ 2 色が変化する放射グラデーション
# include <Siv3D/Brush2D.hpp> // 図形の塗りや枠、線に使う模様・多色グラデーション
# include <Siv3D/GradientRamp.hpp> // RGB・OKLab 補間を選べる多色の線形・放射グラデーション
# include <Siv3D/Pattern/PolkaDot.hpp> // 水玉を正方格子状に並べた模様
# include <Siv3D/Pattern/Halftone.hpp> // 水玉の大きさが徐々に変わるハーフトーン
# include <Siv3D/Pattern/Stripe.hpp> // 等間隔の縞模様（ストライプ）
# include <Siv3D/Pattern/Wave.hpp> // 正弦波の波線を並べた模様（Pattern::Wave）
# include <Siv3D/Pattern/Zigzag.hpp> // 山形の折れ線を並べたジグザグ模様
# include <Siv3D/Pattern/Ripple.hpp> // 同心円を並べた波紋模様
# include <Siv3D/Pattern/Burst.hpp> // 中心から放射状に広がる縞模様
# include <Siv3D/Pattern/Spiral.hpp> // 中心から渦を巻く帯の模様
# include <Siv3D/Pattern/PolarGrid.hpp> // 同心円と放射線による極座標の格子模様
# include <Siv3D/Pattern/Weave.hpp> // 縦横の帯が交互に重なる平織り模様
# include <Siv3D/Pattern/Truchet.hpp> // タイルの円弧が隣同士でつながる模様
# include <Siv3D/Pattern/Grid.hpp> // 縦横の格子模様（Pattern::Grid）
# include <Siv3D/Pattern/DashedGrid.hpp> // 破線による格子模様
# include <Siv3D/Pattern/Checker.hpp> // 2 色を交互に並べた市松模様
# include <Siv3D/Pattern/Triangle.hpp> // 正三角形を敷き詰めた模様（Pattern::Triangle）
# include <Siv3D/Pattern/HexGrid.hpp> // 正六角形の格子模様（ハニカム）
# include <Siv3D/Pattern/Brick.hpp> // れんがや板材を段ごとにずらして積む模様
# include <Siv3D/Pattern/Scales.hpp> // 青海波やうろこのように円弧を重ねた模様
# include <Siv3D/Pattern/Motif.hpp> // 星やハートなどの図形を並べた模様
# include <Siv3D/Pattern/PixelTile.hpp> // 自作の 8×8 ドット絵を敷き詰める模様

////////////////////////////////////////////////////////////////
//
//	2D 図形と曲線
//
////////////////////////////////////////////////////////////////

// 基本図形
# include <Siv3D/2DShapes.hpp> // Rect・Circle・Triangle などの基本図形と交差・包含判定を集約 [ToDo]
# include <Siv3D/Line.hpp> // 始点と終点で表す線分
# include <Siv3D/Rect.hpp> // 位置とサイズを整数で表す長方形
# include <Siv3D/RectF.hpp> // 位置とサイズを double で表す長方形、図形の影（drawShadow）の共通仕様
# include <Siv3D/RoundRect.hpp> // 角の半径を指定する角丸長方形
# include <Siv3D/Circle.hpp> // 中心と半径で表す円
# include <Siv3D/Ellipse.hpp> // 中心と縦横の半径で表す楕円
# include <Siv3D/SuperEllipse.hpp> // 指数で形を調整できるスーパー楕円
# include <Siv3D/Triangle.hpp> // 3 頂点で表す三角形
# include <Siv3D/Quad.hpp> // 4 頂点で表す凸四角形

// 折れ線と多角形
# include <Siv3D/LineString.hpp> // 点列で表す折れ線 [ToDo]
# include <Siv3D/Polygon.hpp> // 穴のある形状も表現できる多角形
# include <Siv3D/MultiPolygon.hpp> // 複数の多角形をまとめて操作
# include <Siv3D/PolygonFailureType.hpp> // 多角形の入力頂点の検証結果
# include <Siv3D/Shape2D.hpp> // 星・矢印・正多角形を生成（Shape2D::Star・Arrow・Ngon）

// 線のスタイル
# include <Siv3D/LineStyle.hpp> // 線のパターン・線端・破線の位相を指定
# include <Siv3D/LinePattern.hpp> // 実線・点線・破線などの種類
# include <Siv3D/LineCap.hpp> // 線端の形状（平ら・四角・丸）
# include <Siv3D/JoinStyle.hpp> // 線のつなぎ目の形状
# include <Siv3D/Stroke.hpp> // 折れ線やベジェ曲線の可変幅描画・先細り・左右の色
# include <Siv3D/CircularDashStyle.hpp> // 円周に沿って並べる破線の設定
# include <Siv3D/RectangularDashStyle.hpp> // 長方形の枠に沿って並べる破線の設定
# include <Siv3D/SpringStyle.hpp> // 線分や距離ジョイントに描くばねの形状

// ベジェ曲線
# include <Siv3D/BezierCurves.hpp> // 2 次・3 次ベジェ曲線の型を集約
# include <Siv3D/Bezier2.hpp> // 制御点が 1 つの 2 次ベジェ曲線
# include <Siv3D/Bezier2Walker.hpp> // 2 次ベジェ曲線上を指定した距離だけ進む
# include <Siv3D/Bezier3.hpp> // 制御点が 2 つの 3 次ベジェ曲線
# include <Siv3D/Bezier3Walker.hpp> // 3 次ベジェ曲線上を指定した距離だけ進む

// スプライン補間と経路
# include <Siv3D/Spline.hpp> // スプライン補間（Spline::Hermite・Spline::CatmullRom）
# include <Siv3D/Spline2D.hpp> // 通過点の列または 3 次ベジェ曲線の列から作る経路
# include <Siv3D/Spline2DBuilder.hpp> // 直線・2 次・3 次ベジェ曲線をつないで経路や閉じた輪郭を作る
# include <Siv3D/Spline2DMeasure.hpp> // 経路上の距離から位置・接線を検索、点を経路に射影して道のりを取得
# include <Siv3D/SplineLocation.hpp> // 区間番号と区間内のパラメータで表す経路上の位置
# include <Siv3D/SplineClosestPoint2D.hpp> // 経路上で指定した点に最も近い位置と座標
# include <Siv3D/CatmullRomParameterization.hpp> // Catmull–Rom 曲線の通過点間の曲がり方
# include <Siv3D/DistanceMode.hpp> // 経路外の距離の扱い（端で止める・繰り返す）

// 曲線の近似
# include <Siv3D/CurveQuality.hpp> // 曲線を線分で近似するときの分割数を調整する係数
# include <Siv3D/PointsPerCircle.hpp> // 円周を近似するときの 1 周あたりの分割数

// 2D メッシュと頂点データ
# include <Siv3D/Mesh2D.hpp> // 頂点と三角形の配列で構成する描画用メッシュ
# include <Siv3D/Vertex2D.hpp> // 位置・UV 座標・色を持つ 2D 頂点
# include <Siv3D/TriangleIndex.hpp> // 三角形を構成する 16 ビットの頂点インデックス
# include <Siv3D/TriangleIndex32.hpp> // 三角形を構成する 32 ビットの頂点インデックス
# include <Siv3D/FloatRect.hpp> // 左・上・右・下の各辺の座標を float で表す長方形
# include <Siv3D/FloatQuad.hpp> // 4 つの Float2 で頂点を表す四角形

////////////////////////////////////////////////////////////////
//
//	2D 幾何アルゴリズム
//
////////////////////////////////////////////////////////////////

// 交差・重なり・包含判定
# include <Siv3D/Geometry2D/Intersects.hpp> // 接触を含む図形同士の交差判定
# include <Siv3D/Geometry2D/IntersectsAt.hpp> // 図形同士の孤立した交点を取得
# include <Siv3D/Geometry2D/Overlaps.hpp> // 重なりに正の面積があるかを判定
# include <Siv3D/Geometry2D/Contains.hpp> // 境界を含めて相手全体が収まるかを判定
# include <Siv3D/Geometry2D/PointContainment.hpp> // 頂点列で表した多角形の点包含判定（ContainsPoint）

// 距離と最近点
# include <Siv3D/Geometry2D/Distance.hpp> // 図形間の最短距離と最近点対（Distance・ClosestPoints）
# include <Siv3D/Geometry2D/ClosestPoints2D.hpp> // 2 つの図形上の最近点とその距離を格納
# include <Siv3D/Geometry2D/SignedDistance.hpp> // 境界までの符号付き距離と境界上の最近点（ClosestPointOnBoundary）
# include <Siv3D/Geometry2D/DiscreteDistance.hpp> // 折れ線間の離散フレシェ距離・片方向の離散ハウスドルフ距離

// レイキャスト
# include <Siv3D/Ray2D.hpp> // 始点と方向で表す半直線（レイ）
# include <Siv3D/Geometry2D/Raycast.hpp> // レイが図形の境界に最初に当たる位置を検索
# include <Siv3D/RaycastHit2D.hpp> // レイのヒット位置・法線などの結果

// 多角形の処理
# include <Siv3D/Geometry2D/PolygonBoolean.hpp> // 多角形の集合演算（And・Or・Xor）とくり抜き（差集合の Subtract）
# include <Siv3D/Geometry2D/ComposePolygons.hpp> // 外周と穴のリングから多角形を組み立てる
# include <Siv3D/Geometry2D/IsClockwise.hpp> // 点列の向きの判定・時計回りへの反転
# include <Siv3D/Geometry2D/PoleOfInaccessibility.hpp> // 多角形の内部で境界から最も遠い点（到達不能極）を近似

// 点群を囲む図形
# include <Siv3D/Geometry2D/BoundingRect.hpp> // 点群の外接長方形を計算
# include <Siv3D/Geometry2D/ConvexHull.hpp> // 点群の凸包を計算
# include <Siv3D/Geometry2D/SmallestEnclosingCircle.hpp> // 点群の最小包含円を計算

// 手描き風の線
# include <Siv3D/Geometry2D/Jitter.hpp> // 線や図形の輪郭に揺らぎを加えて折れ線を生成
# include <Siv3D/Geometry2D/JitterSettings.hpp> // 揺らぎの強さ・細かさ・ノイズの設定
# include <Siv3D/Geometry2D/JitterEndpointSettings.hpp> // 端点での揺らぎと減衰範囲の設定
# include <Siv3D/Geometry2D/JitterEndpointMode.hpp> // 端点の揺れ方（自由・減衰・固定）

// 平面分割と矩形の詰め込み
# include <Siv3D/Subdivision2D.hpp> // 点群からドロネー三角形分割・ボロノイ図を生成
# include <Siv3D/VoronoiCell.hpp> // ボロノイ領域の頂点列と母点
# include <Siv3D/RectanglePack.hpp> // 複数の長方形を 1 つの領域に詰め込む（RectanglePack::Pack）

////////////////////////////////////////////////////////////////
//
//	3D 形状とモデリング
//
////////////////////////////////////////////////////////////////

// 基本立体
# include <Siv3D/Box.hpp> // 座標軸に平行な直方体
# include <Siv3D/Sphere.hpp> // 中心と半径で表す球
# include <Siv3D/BoxFace.hpp> // 直方体のメッシュで生成する面を選択
# include <Siv3D/BoxUVMapping.hpp> // 直方体の各面に割り当てる UV 矩形

// 3D メッシュと組み立て
# include <Siv3D/Mesh3D.hpp> // 3D メッシュの生成・編集・OBJ 出力（saveOBJ）
# include <Siv3D/Mesh3DBuilder.hpp> // 複数の立体を 1 つのメッシュに直接生成
# include <Siv3D/Mesh3DAssembly.hpp> // 部品を階層的に組み立ててメッシュに統合し、OBJ と MTL に出力
# include <Siv3D/Mesh3DPlacement.hpp> // 立体・部品・ロフト断面の配置変換
# include <Siv3D/Vertex3D.hpp> // 位置・法線・UV 座標・接線を持つ 3D 頂点
# include <Siv3D/VertexNormalWeighting.hpp> // 頂点法線を計算する際の重み付け

// マテリアル
# include <Siv3D/Material.hpp> // 金属度と粗さで質感を表す PBR マテリアル
# include <Siv3D/MaterialTextureSource.hpp> // テクスチャのファイルパスと UV セットの指定
# include <Siv3D/MaterialAlphaMode.hpp> // 材質のアルファ値の扱い（不透明・マスク・ブレンド）

////////////////////////////////////////////////////////////////
//
//	システムと実行環境
//
////////////////////////////////////////////////////////////////

// アプリの起動・更新・終了
# include <Siv3D/System.hpp> // メインループの更新と終了（System::Update・Exit）、URL やファイルを開く（OpenInBrowser・LaunchFile） [ToDo]
# include <Siv3D/UserAction.hpp> // 閉じるボタンや Esc キーなどアプリの終了条件
# include <Siv3D/CommandLine.hpp> // コマンドライン引数の取得（System::GetCommandLineArgs）
# include <Siv3D/EngineOption.hpp> // 起動時の設定（SIV3D_SET）。低遅延・安定表示の選択、Windows 版の Direct3D 11 ドライバーの選択

// ユーザと実行環境
# include <Siv3D/UserInfo.hpp> // ユーザ名・言語・ロケールの取得（System::GetUserInfo）
# include <Siv3D/EnvironmentVariable.hpp> // 名前を指定して環境変数の値を取得
# include <Siv3D/CPUInfo.hpp> // CPU の命令セットと AVX・AVX2 の対応判定
# include <Siv3D/UUIDValue.hpp> // UUID の生成と文字列変換

// ディスプレイとドライブ
# include <Siv3D/MonitorInfo.hpp> // モニターの列挙と現在のモニターの取得（System::GetCurrentMonitor）
# include <Siv3D/DisplayResolution.hpp> // HD・フル HD・4K などの画面解像度の定数
# include <Siv3D/DriveInfo.hpp> // ドライブの列挙と空き容量の取得（System::EnumerateDrives）
# include <Siv3D/DriveType.hpp> // 固定ディスク・リムーバブルドライブなどの種類

// 電源とバッテリー
# include <Siv3D/PowerStatus.hpp> // 電源状態とバッテリー残量の取得（System::GetPowerStatus）
# include <Siv3D/ExternalPowerStatus.hpp> // 外部電源の接続状態
# include <Siv3D/BatteryChargeStatus.hpp> // バッテリーの充電状態

// ライセンス
# include <Siv3D/LicenseManager.hpp> // ライセンスの登録と一覧のブラウザ表示
# include <Siv3D/LicenseInfo.hpp> // ライセンスの見出し・著作権表示・本文

////////////////////////////////////////////////////////////////
//
//	ウィンドウとシーン
//
////////////////////////////////////////////////////////////////

// ウィンドウの操作
# include <Siv3D/Window.hpp> // タイトル・位置・サイズの変更とフルスクリーン切り替え [ToDo]
# include <Siv3D/WindowState.hpp> // ウィンドウの位置・サイズ・フォーカスなどの状態
# include <Siv3D/WindowStyle.hpp> // ウィンドウの枠の有無とサイズ変更の可否

// シーンの表示と時間
# include <Siv3D/Scene.hpp> // サイズ・背景色・時間の制御（Scene::DeltaTime・AppDeltaTime・一時停止・時間倍率）
# include <Siv3D/SceneConfig.hpp> // 固定サイズ・ウィンドウ追従・ドット絵向け（PixelArt）の表示設定
# include <Siv3D/SceneSizeMode.hpp> // シーンサイズを固定するかウィンドウに合わせるかを指定
# include <Siv3D/SceneResolutionMode.hpp> // 描画解像度をシーンと同じにするか表示領域に合わせて増やすかを指定
# include <Siv3D/FullscreenSceneMode.hpp> // 全画面中もシーンサイズを自動変更するかを指定
# include <Siv3D/MSAASampleCount.hpp> // アンチエイリアスのサンプル数（MSAA）

////////////////////////////////////////////////////////////////
//
//	入力デバイス
//
////////////////////////////////////////////////////////////////

// キーとボタンの入力判定
# include <Siv3D/InputTypes.hpp> // 単独の入力・組み合わせ・グループを集約
# include <Siv3D/Input.hpp> // 押した瞬間・押下中・離した瞬間の判定（down・pressed・up）
# include <Siv3D/InputCombination.hpp> // 2 つの入力の組み合わせ（KeyControl + KeyS など）
# include <Siv3D/InputGroup.hpp> // 複数の入力のいずれかを判定（KeySpace | MouseL など）
# include <Siv3D/InputState.hpp> // ボタンの押下状態と押下時間の記録
# include <Siv3D/InputDeviceType.hpp> // キーボード・マウスなど入力元の種類

// キーボード・マウス・カーソル
# include <Siv3D/Keyboard.hpp> // KeySpace などのキー定数と入力のあったキーの一覧
# include <Siv3D/TextInput.hpp> // 文字入力の開始・停止、確定文字と IME の変換中の文字列、候補の表示位置
# include <Siv3D/Mouse.hpp> // マウスボタン（MouseL・MouseR など）とホイールの回転量
# include <Siv3D/Cursor.hpp> // マウスカーソルの位置と移動量（Cursor::Pos・Cursor::Delta）
# include <Siv3D/CursorStyle.hpp> // マウスカーソルの形状の登録と切り替え

// ゲームコントローラ
//# include <Siv3D/GamepadInfo.hpp>
//# include <Siv3D/Gamepad.hpp>
//# include <Siv3D/JoyCon.hpp>
//# include <Siv3D/ProController.hpp>
//# include <Siv3D/DeadZone.hpp>
//# include <Siv3D/XInput.hpp>
//# include <Siv3D/XInputVibration.hpp>

// ペンタブレット
# include <Siv3D/Pentablet.hpp> // ペンタブレットの接続確認と入力状態の取得（Pentablet::GetState）
# include <Siv3D/PenState.hpp> // ペンの筆圧・傾き・消しゴムモードなどの状態
# include <Siv3D/PenCapabilities.hpp> // 対応する入力項目と筆圧の段階数

// ハンドトラッキング
//# include <Siv3D/Leap.hpp>

////////////////////////////////////////////////////////////////
//
//	OS 連携
//
////////////////////////////////////////////////////////////////

// クリップボード・共有・ブラウザ
# include <Siv3D/Clipboard.hpp> // クリップボードへのコピーと貼り付け（テキスト・画像・ファイルパスなど）
# include <Siv3D/NativeShare.hpp> // 画像を共有する OS の画面を表示
# include <Siv3D/BrowserApp.hpp> // Web ブラウザの実行ファイルのパスを取得（System::GetWebBrowserPath）

// ファイルとフォルダの選択ダイアログ
# include <Siv3D/Dialog.hpp> // ファイルを開く・保存先やフォルダを選ぶ（Dialog::OpenFile など）
# include <Siv3D/FileDialogFilter.hpp> // ファイル選択時の拡張子フィルタ
# include <Siv3D/OpenFileDialogOptions.hpp> // ファイルを開くダイアログの設定
# include <Siv3D/SaveFileDialogOptions.hpp> // ファイルを保存するダイアログの設定
# include <Siv3D/SelectFolderDialogOptions.hpp> // フォルダを選択するダイアログの設定

// ドラッグ＆ドロップ
# include <Siv3D/DragDrop.hpp> // ファイルとテキストのドラッグ開始・ドロップ受付
# include <Siv3D/DragStatus.hpp> // ウィンドウ上でドラッグ中の位置と種類
# include <Siv3D/DragDropItemType.hpp> // ドラッグ対象の種類（ファイルパス・テキスト）
# include <Siv3D/DroppedFilePath.hpp> // ドロップされたファイルのパス・位置・時刻
# include <Siv3D/DroppedText.hpp> // ドロップされたテキストの内容・位置・時刻

// メッセージボックス
# include <Siv3D/MessageBox.hpp> // メッセージを表示・操作を確認（Dialog::ShowMessage, AskOkCancel, AskYesNo）
# include <Siv3D/MessageBoxStyle.hpp> // 情報・警告・エラーなどの表示スタイル
# include <Siv3D/MessageBoxResult.hpp> // メッセージボックスで選択したボタンや表示失敗

// 通知
# include <Siv3D/Notifications.hpp> // OS の通知の許可要求・表示・取り消し・応答の取得
# include <Siv3D/NotificationAvailability.hpp> // 通知機能の利用可否
# include <Siv3D/NotificationRequest.hpp> // 通知のタイトル・本文・添付画像・通知音の設定
# include <Siv3D/NotificationActionCategory.hpp> // 通知に表示するアクションボタンの組み合わせ
# include <Siv3D/NotificationResponse.hpp> // 通知 ID と選択したアクションなどの応答内容
# include <Siv3D/NotificationResponseType.hpp> // 通知のクリック・終了・失敗などの応答の種類

// 文章読み上げ
//# include <Siv3D/LanguageCode.hpp>
# include <Siv3D/TextToSpeech.hpp> // テキストから読み上げ音声を Wave に合成（TextToSpeech::Synthesize）
//# include <Siv3D/Say.hpp>
//# include <Siv3D/KlattTTSParameters.hpp>
//# include <Siv3D/KlattTTS.hpp>

////////////////////////////////////////////////////////////////
//
//	ログと簡易入出力
//
////////////////////////////////////////////////////////////////

// ログ出力
# include <Siv3D/Logger.hpp> // ログの出力とエンジンのログレベルの設定
# include <Siv3D/LogLevel.hpp> // エラー・警告などのログレベル
# include <Siv3D/LoggerBuffer.hpp> // Logger << で連結した値の出力バッファ

// コンソール入出力
# include <Siv3D/Console.hpp> // コンソールへの出力と標準入力からの読み取り
# include <Siv3D/ConsoleBuffer.hpp> // Console << で連結した値の出力バッファ

// 画面への簡易出力
# include <Siv3D/Print.hpp> // 画面へのテキスト出力と消去（Print・ClearPrint）
# include <Siv3D/PrintBuffer.hpp> // Print << で連結した値の出力バッファ

////////////////////////////////////////////////////////////////
//
//	ネットワークと通信
//
////////////////////////////////////////////////////////////////

// ネットワーク情報とアドレス
# include <Siv3D/Network.hpp> // インターネット接続状態の確認とローカル IPv4 アドレスの列挙
# include <Siv3D/IPv4Address.hpp> // IPv4 アドレスの判定と文字列変換
# include <Siv3D/IPv4Endpoint.hpp> // IPv4 アドレスとポート番号の組

// URL、HTTP、WebSocket
# include <Siv3D/URL.hpp> // URL を表す文字列と文字列ビュー（URL・URLView）
# include <Siv3D/HTTPStatusCode.hpp> // HTTP ステータスコードと成功・リダイレクト・エラーの判定
# include <Siv3D/HTTPRequest.hpp> // HTTP の要求、ヘッダ、認証、タイムアウト（HTTPOptions）
# include <Siv3D/HTTPResponse.hpp> // HTTP の応答と通信エラー、本文の取得と JSON 解析
# include <Siv3D/HTTPProgress.hpp> // HTTP の送受信の進捗
# include <Siv3D/AsyncHTTPTask.hpp> // 非同期 HTTP 通信の中止と結果の取得
# include <Siv3D/SimpleHTTP.hpp> // HTTP 通信（GET・POST・JSON 送信）
# include <Siv3D/WebSocket.hpp> // WebSocket クライアント（テキスト・バイナリ・JSON 送信とイベント受信）

// Web サービス
# include <Siv3D/Twitter.hpp> // X（旧 Twitter）の投稿・検索画面などをブラウザで開く

// TCP 通信
//# include <Siv3D/TCPError.hpp>
//# include <Siv3D/TCPServer.hpp>
//# include <Siv3D/TCPClient.hpp>

// OSC 通信
# include <Siv3D/OSCSender.hpp> // OSC メッセージの送信
# include <Siv3D/OSCMessage.hpp> // 送信用の OSC メッセージを組み立てる
# include <Siv3D/OSCReceiver.hpp> // OSC メッセージの受信とキューからの取り出し
# include <Siv3D/OSCReceivedMessage.hpp> // 受信した OSC メッセージのアドレスパターンと引数
# include <Siv3D/OSCArgument.hpp> // OSC の受信引数から型を指定して値を取得
# include <Siv3D/OSCTypeTag.hpp> // OSC の引数の型を表すタグ

// シリアル通信
# include <Siv3D/Serial.hpp> // シリアルポートの設定とデータの送受信
# include <Siv3D/SerialPortInfo.hpp> // シリアルポートの列挙（System::EnumerateSerialPorts）

////////////////////////////////////////////////////////////////
//
//	画像と画像処理
//
////////////////////////////////////////////////////////////////

// 画像データと矩形領域
# include <Siv3D/Image.hpp> // CPU 上の画像の生成・読み込み・画素編集・保存 [ToDo]
# include <Siv3D/ImageView.hpp> // Image の矩形領域を参照する読み取り専用ビュー
# include <Siv3D/MutableImageView.hpp> // Image の矩形領域を直接編集できるビュー

// 画素の合成と画像への描画
# include <Siv3D/ImagePixel.hpp> // 画素の上書きとアルファ合成
# include <Siv3D/ImagePaintTarget.hpp> // 図形の描き込み先とアルファ表現
# include <Siv3D/ImageDraw.hpp> // Image への図形の描画と塗りつぶし

// 画像処理
# include <Siv3D/ImageProcessing.hpp> // 画素の生成、拡大縮小、ミップマップの段数とサイズ
# include <Siv3D/ImageBorder.hpp> // 画像外の画素の扱い
# include <Siv3D/ImageTransform.hpp> // 切り出し・反転・回転・補間・アフィン変換・射影変換
# include <Siv3D/ImageColor.hpp> // 色調補正・二値化・モザイク・塗りつぶし
# include <Siv3D/ImageDither.hpp> // 減色時のディザ方式
# include <Siv3D/ImageQuantization.hpp> // 画像の減色とカラーパレットの生成・適用
# include <Siv3D/PaletteMapper.hpp> // 複数の画像を同じパレットで減色
# include <Siv3D/ImageFilter.hpp> // ぼかし・鮮鋭化・膨張・収縮・輪郭・距離場
# include <Siv3D/ColorGradient.hpp> // 任意の位置と色で作るグラデーション
# include <Siv3D/ImageContours.hpp> // 二値化した画像から外周と穴の輪郭を抽出
# include <Siv3D/ImageMask.hpp> // アルファマスク・色付け・重ね合わせ・透明余白の切り詰め
# include <Siv3D/AlphaSampler2D.hpp> // 画像のアルファを重みにした画素の抽選
# include <Siv3D/SpriteSheetLayout.hpp> // 等寸のコマと余白を持つスプライトシートの配置
# include <Siv3D/ShapeMask.hpp> // 図形の塗りや枠から白いマスク画像を生成
# include <Siv3D/ProceduralImage.hpp> // 粒子・アイテム・UI 用の画像と連番を生成（光点、光跡、玉ボケ、星、花びら、筆跡、粉、風、煙、炎、結晶、宝石など）・着色・縁取り
//# include <Siv3D/BoxFilterSize.hpp>

// 物体検出と領域抽出
//# include <Siv3D/CascadeClassifier.hpp>
//# include <Siv3D/GrabCutClass.hpp>
//# include <Siv3D/GrabCut.hpp>

////////////////////////////////////////////////////////////////
//
//	画像形式と PDF
//
////////////////////////////////////////////////////////////////

// 画像ファイルの情報
# include <Siv3D/ImageInfo.hpp> // 画像のサイズ・ファイル形式・画素形式・アニメーションの有無
# include <Siv3D/ImageFormat.hpp> // PNG・JPEG などの画像形式
# include <Siv3D/ImagePixelFormat.hpp> // RGB・RGBA・グレースケールなどの画素形式
# include <Siv3D/Exif.hpp> // 写真の撮影日時やカメラ情報などの取得（Exif::Read）

// 画像の読み書き
# include <Siv3D/ImageDecoder.hpp> // 画像情報の取得（GetImageInfo）・読み込み・デコーダの登録
# include <Siv3D/ImageEncoder.hpp> // 画像の保存・メモリへのエンコード・エンコーダの登録
# include <Siv3D/IImageDecoder.hpp> // 独自の画像デコーダを実装するインタフェース
# include <Siv3D/IImageEncoder.hpp> // 独自の画像エンコーダを実装するインタフェース

// 画像のコーデック
# include <Siv3D/ImageFormat/PNGDecoder.hpp> // PNG 画像の読み込み（16 ビットグレースケールにも対応）
# include <Siv3D/ImageFormat/PNGEncoder.hpp> // PNG 静止画の保存・圧縮レベルの指定と APNG の一括保存
# include <Siv3D/PNGFilter.hpp> // PNG の圧縮前に使う可逆フィルタの候補
# include <Siv3D/ImageFormat/JPEGDecoder.hpp> // JPEG 画像の読み込み
# include <Siv3D/ImageFormat/JPEGEncoder.hpp> // JPEG 画像の書き出しと画質の指定
# include <Siv3D/ImageFormat/BMPDecoder.hpp> // BMP 画像の読み込み
# include <Siv3D/ImageFormat/BMPEncoder.hpp> // BMP 画像の書き出し
# include <Siv3D/ImageFormat/GIFDecoder.hpp> // GIF 画像の読み込み
# include <Siv3D/ImageFormat/GIFEncoder.hpp> // GIF 静止画の保存とアニメーション GIF の一括保存
# include <Siv3D/ImageFormat/TGADecoder.hpp> // TGA 画像の読み込み
# include <Siv3D/ImageFormat/TGAEncoder.hpp> // TGA 画像の書き出し
# include <Siv3D/PPMType.hpp> // PPM・PGM・PBM のテキスト形式とバイナリ形式
# include <Siv3D/ImageFormat/PPMDecoder.hpp> // PPM・PGM・PBM 画像の読み込み
# include <Siv3D/ImageFormat/PPMEncoder.hpp> // PPM・PGM・PBM 画像の書き出し
# include <Siv3D/TIFFCompression.hpp> // TIFF の可逆圧縮方式
# include <Siv3D/ImageFormat/TIFFDecoder.hpp> // TIFF 画像の読み込み（16 ビットグレースケールにも対応）
# include <Siv3D/ImageFormat/TIFFEncoder.hpp> // TIFF 画像の書き出しと圧縮方式の指定
# include <Siv3D/ImageFormat/WebPDecoder.hpp> // WebP 静止画とアニメーション WebP の先頭フレームの読み込み
# include <Siv3D/ImageFormat/WebPEncoder.hpp> // WebP 静止画の可逆・非可逆保存とアニメーション WebP の一括保存
//# include <Siv3D/ImageFormat/JPEG2000Decoder.hpp>
//# include <Siv3D/ImageFormat/JPEG2000Encoder.hpp>

// アニメーション画像
# include <Siv3D/AnimatedImageDecoder.hpp> // GIF・APNG・アニメーション WebP の全フレームを一括で読み込む（DecodeAnimatedImage）
# include <Siv3D/AnimatedImageReader.hpp> // GIF・APNG・アニメーション WebP を 1 フレームずつ読み込む（readFrame）
# include <Siv3D/AnimatedImage.hpp> // アニメーション画像の全フレームと再生情報
# include <Siv3D/AnimatedImageFrame.hpp> // 合成済みの 1 フレームの画像と表示時間
# include <Siv3D/AnimatedImageInfo.hpp> // フレーム数・再生時間・再生回数などの情報
# include <Siv3D/AnimatedImageDecodeOptions.hpp> // デコード時のメモリ使用量の上限などの設定
# include <Siv3D/AnimatedImageDecodeResult.hpp> // 全フレームの一括デコード結果
# include <Siv3D/AnimatedImageReadResult.hpp> // 1 フレームの読み込み結果
# include <Siv3D/AnimatedImageReadStatus.hpp> // フレームの読み込み状態（成功・終端・エラー）
# include <Siv3D/AnimatedImageDecodeError.hpp> // アニメーション画像のデコード失敗の原因
# include <Siv3D/AnimatedImageEncodeError.hpp> // アニメーション画像の書き出し失敗の原因
# include <Siv3D/AnimatedGIFOptions.hpp> // アニメーション GIF のパレット・減色の設定
# include <Siv3D/AnimatedGIFWriter.hpp> // アニメーション GIF を 1 フレームずつ書き出す
# include <Siv3D/AnimatedPNGOptions.hpp> // APNG のフィルタ・圧縮レベルなどの設定
# include <Siv3D/AnimatedPNGWriter.hpp> // APNG を 1 フレームずつ書き出す
# include <Siv3D/AnimatedWebPOptions.hpp> // アニメーション WebP の圧縮方式・画質などの設定
# include <Siv3D/AnimatedWebPWriter.hpp> // アニメーション WebP を 1 フレームずつ書き出す

// SVG
# include <Siv3D/SVG.hpp> // SVG ファイルや文字列の読み込みと画像化（SVG::render）
# include <Siv3D/ImageFormat/SVGDecoder.hpp> // SVG を Image に変換するデコーダ

// QR コード
# include <Siv3D/QR.hpp> // 文字列・バイナリから QR コードを生成し、画像や SVG に変換

// テクスチャ圧縮
# include <Siv3D/BCnData.hpp> // BCn 圧縮データとテクスチャ形式
# include <Siv3D/ImageFormat/BCnDecoder.hpp> // BCn 画像の展開と圧縮データの直接取得
# include <Siv3D/ImageFormat/BCnEncoder.hpp> // DDS の保存と圧縮（既定の BC7 と BC1・BC3・BC4・BC5）
# include <Siv3D/BC7Preset.hpp> // BC7 圧縮の速度と品質のプリセット

// PDF
# include <Siv3D/PDFDocument.hpp> // PDF の読み込みとページの画像化（renderPage）
# include <Siv3D/RenderedPDFPage.hpp> // PDF ページの描画結果とリンク情報
# include <Siv3D/PDFRenderOptions.hpp> // ページの拡大率・回転などの描画設定
# include <Siv3D/PDFLinkInfo.hpp> // PDF 内のページや外部 URL へのリンク情報

////////////////////////////////////////////////////////////////
//
//	音声データと音声処理
//
////////////////////////////////////////////////////////////////

// 波形とサンプリング周波数
# include <Siv3D/Wave.hpp> // ステレオ音声の波形データの生成・読み込み・編集・保存、楽器の単音合成
# include <Siv3D/WaveView.hpp> // サンプリング周波数を保って波形の区間をコピーせずに参照
# include <Siv3D/WaveProcessing.hpp> // 波形の合成・音量解析・無音除去・波形表示用の集計・リサンプリング

// 音声再生
# include <Siv3D/AudioPlaybackOptions.hpp> // 再生時の音量・左右のバランス・再生速度
# include <Siv3D/AudioFadeCurve.hpp> // クロスフェードの音量変化の曲線
# include <Siv3D/AudioMixer.hpp> // 音声出力の事前準備・バスごとの音量調整・マスター音量・ミュート
# include <Siv3D/SoundEffect.hpp> // 効果音の多重再生と 1 音ごとの操作
# include <Siv3D/AudioTrack.hpp> // BGM やセリフの再生・一時停止・シーク・区間ループ・ストリーミング・フェード
# include <Siv3D/AudioTrackGroup.hpp> // 複数の曲の同期再生・アレンジのクロスフェード

// ステレオサンプル
# include <Siv3D/StereoSamples.hpp> // 整数と浮動小数点のステレオサンプル型を集約
# include <Siv3D/StereoSampleInt16.hpp> // 左右各 16 ビット整数の音声サンプル
# include <Siv3D/StereoSampleFloat32.hpp> // 左右各 32 ビット浮動小数点の音声サンプル

// MIDI とサウンドフォント
# include <Siv3D/MIDIKey.hpp> // 音名に対応する MIDI ノート番号
# include <Siv3D/MIDITypes.hpp> // MIDI のイベント・ノート・読み込み条件・診断情報
# include <Siv3D/MIDITimeline.hpp> // 演奏位置と同期したノート・ループ区間の取得
# include <Siv3D/MIDISequence.hpp> // 標準 MIDI ファイルの読み書き・譜面やテンポの取得
# include <Siv3D/MIDISequenceBuilder.hpp> // MIDI の作成と編集
# include <Siv3D/GMInstrument.hpp> // General MIDI の楽器
# include <Siv3D/SoundFont.hpp> // 標準・外部サウンドフォントの音色検索・単音や MIDI の波形合成

// 音声ファイルの読み書き
# include <Siv3D/AudioFormat.hpp> // WAV・MP3 などの音声形式
# include <Siv3D/AudioInfo.hpp> // 音声ファイルの形式・サンプリング周波数・チャンネル数・フレーム数
# include <Siv3D/AudioLoopInfo.hpp> // 音声ファイルに記録されたループ区間
# include <Siv3D/AudioDecoder.hpp> // 音声情報の取得・Wave への読み込み・デコーダの登録
# include <Siv3D/AudioEncoder.hpp> // Wave の保存・メモリへのエンコード・エンコーダの登録
# include <Siv3D/IAudioDecoder.hpp> // 独自の音声デコーダを実装するインタフェース
# include <Siv3D/IAudioEncoder.hpp> // 独自の音声エンコーダを実装するインタフェース

// 音声コーデック
# include <Siv3D/AudioFormat/WAVDecoder.hpp> // WAV 音声の読み込み
# include <Siv3D/AudioFormat/WAVEncoder.hpp> // WAV 音声の書き出し
# include <Siv3D/WAVSaveFormat.hpp> // WAV のサンプル形式とモノラル・ステレオの選択
# include <Siv3D/AudioFormat/AIFFDecoder.hpp> // AIFF・AIFF-C 音声の読み込み
# include <Siv3D/AudioFormat/AIFFEncoder.hpp> // AIFF 音声の書き出し
# include <Siv3D/AIFFSaveFormat.hpp> // AIFF のビット深度とモノラル・ステレオの選択
# include <Siv3D/AudioFormat/MP3Decoder.hpp> // MP3 音声の読み込み
# include <Siv3D/AudioFormat/MP3Encoder.hpp> // MP3 音声の書き出し
# include <Siv3D/MP3Quality.hpp> // MP3 のエンコード品質
# include <Siv3D/AudioFormat/AACDecoder.hpp> // AAC-LC 音声（ADTS・M4A）の読み込み
# include <Siv3D/AudioFormat/AACEncoder.hpp> // AAC（ADTS）音声の書き出し
# include <Siv3D/AudioFormat/M4AEncoder.hpp> // M4A（AAC-LC）音声の書き出し
# include <Siv3D/AACQuality.hpp> // AAC のエンコード品質
# include <Siv3D/AudioFormat/OggVorbisDecoder.hpp> // Ogg Vorbis 音声の読み込み
# include <Siv3D/AudioFormat/OggVorbisEncoder.hpp> // Ogg Vorbis 音声の書き出し
# include <Siv3D/OggVorbisQuality.hpp> // Ogg Vorbis のエンコード品質
# include <Siv3D/AudioFormat/OpusDecoder.hpp> // Ogg Opus 音声の読み込み
# include <Siv3D/AudioFormat/OpusEncoder.hpp> // Ogg Opus 音声の書き出し
# include <Siv3D/OpusQuality.hpp> // Opus のエンコード品質
# include <Siv3D/AudioFormat/FLACDecoder.hpp> // FLAC 音声の読み込み
# include <Siv3D/AudioFormat/FLACEncoder.hpp> // FLAC 音声の書き出し
# include <Siv3D/FLACSaveFormat.hpp> // FLAC のビット深度とモノラル・ステレオの選択
//# include <Siv3D/AudioFormat/MIDIDecoder.hpp>
//# include <Siv3D/AudioFormat/WMADecoder.hpp>

// 録音デバイス
# include <Siv3D/MicrophoneInfo.hpp> // マイクの列挙（System::EnumerateMicrophones）

////////////////////////////////////////////////////////////////
//
//	グラフィックスとテクスチャ
//
////////////////////////////////////////////////////////////////

// アセットの識別と共有
# include <Siv3D/AssetHandle.hpp> // テクスチャやフォントなどのアセットを共有するハンドル
# include <Siv3D/AssetID.hpp> // アセットの種類ごとに区別される ID
# include <Siv3D/AssetIDWrapper.hpp> // ID に対応するアセットの寿命を管理するラッパー

// テクスチャと部分描画
# include <Siv3D/Texture.hpp> // 画像を GPU に保持して繰り返し描画
# include <Siv3D/TextureRegion.hpp> // 元のテクスチャを共有して一部を切り出し・拡大縮小
# include <Siv3D/SpriteSheet.hpp> // スプライトシートのコマ選択と連番アニメーション
# include <Siv3D/TexturedQuad.hpp> // テクスチャを貼り付けた四角形
# include <Siv3D/TexturedCircle.hpp> // テクスチャを貼り付けた円や扇形の描画
# include <Siv3D/TexturedRoundRect.hpp> // テクスチャを貼り付けた角丸長方形
# include <Siv3D/NinePatch.hpp> // 四隅を保って枠と中央を伸縮・反復する 9 パッチ

// テクスチャの作成設定と画素形式
# include <Siv3D/TextureDesc.hpp> // ミップマップ・sRGB・SDF の設定
# include <Siv3D/TextureDescBuilder.hpp> // テクスチャの作成設定を項目ごとに指定
# include <Siv3D/TexturePixelFormat.hpp> // テクスチャの画素形式を表す列挙型
# include <Siv3D/TextureFormat.hpp> // 画素形式からチャンネル数やデータサイズを取得

// テクスチャの更新とオフスクリーン描画
# include <Siv3D/DynamicTexture.hpp> // CPU 側の画像でテクスチャの全体や一部を更新
# include <Siv3D/RenderTexture.hpp> // オフスクリーン描画と描画結果の読み戻し
# include <Siv3D/MSRenderTexture.hpp> // MSAA 対応のオフスクリーン描画先（resolve で結果を反映）
# include <Siv3D/ColorRenderTarget.hpp> // RenderTexture と MSRenderTexture に共通の描画先ハンドル
# include <Siv3D/RenderTextureOps.hpp> // テクスチャのコピー・リサンプリング・ぼかし（GaussianBlur など）
# include <Siv3D/Layer2D.hpp> // 図形や文字をまとめて記録し、全体に色を乗算したりフェードしたりできるレイヤー
# include <Siv3D/GlowQuality.hpp> // 発光の描画品質（Fast・Balanced・High、解像度倍率と MSAA）
# include <Siv3D/GlowLayer2D.hpp> // 指定した図形やテクスチャをまとめて発光させるレイヤー
# include <Siv3D/ShadowQuality.hpp> // 影の描画品質（Fast・Balanced・High）
# include <Siv3D/ShadowLayer2D.hpp> // 図形・テクスチャ・文字の不透明度から影や単色の光彩を描くレイヤー

////////////////////////////////////////////////////////////////
//
//	描画制御とシェーダー
//
////////////////////////////////////////////////////////////////

// 描画設定とコマンド
# include <Siv3D/Graphics.hpp> // 垂直同期（VSync）の設定とシェーダーのスロット数
# include <Siv3D/Graphics2D.hpp> // 2D 描画状態の取得と描画コマンドの発行（Graphics2D::Flush）

// 2D 描画の一時的な設定変更
# include <Siv3D/ScopedRenderStates2D.hpp> // ブレンド・ラスタライザー・サンプラーの切り替え
# include <Siv3D/ScopedColorMul2D.hpp> // 描画色と不透明度を一括で乗算
# include <Siv3D/ScopedColorAdd2D.hpp> // 描画色に加算する色
# include <Siv3D/ScopedScissorRect2D.hpp> // 矩形で描画をクリッピング（シザー）
# include <Siv3D/ScopedCullingRect2D.hpp> // 指定範囲の外にある描画を省く（カリング）
# include <Siv3D/ScopedViewport2D.hpp> // 描画の原点と描画範囲を変更（ビューポート）
# include <Siv3D/ScopedRenderTarget2D.hpp> // 描画先をレンダーテクスチャなどに切り替え
# include <Siv3D/Transformer2D.hpp> // 描画とカーソルの座標変換（移動・回転・拡大縮小）
# include <Siv3D/ScopedQuadWarp2D.hpp> // 四角形に合わせて 2D 描画を変形する射影変換

// ブレンドと色の書き込み
# include <Siv3D/BlendState.hpp> // アルファ合成・加算・乗算などのブレンド設定
# include <Siv3D/BlendStateBuilder.hpp> // RGB とアルファの合成方法を個別に指定
# include <Siv3D/BlendFactor.hpp> // 描画色と描画先の色に掛けるブレンド係数
# include <Siv3D/BlendOperation.hpp> // 加算・減算などのブレンド演算
# include <Siv3D/ColorWriteMask.hpp> // 描画先に書き込む RGBA 成分を選択

// ラスタライズと深度テスト
# include <Siv3D/RasterizerState.hpp> // 三角形の塗りつぶし・カリングなどの設定
# include <Siv3D/RasterizerStateBuilder.hpp> // ラスタライザーの設定を項目ごとに指定
# include <Siv3D/TriangleFillMode.hpp> // 塗りつぶしとワイヤーフレームの選択
# include <Siv3D/CullMode.hpp> // 面の向きに応じた描画の省略
# include <Siv3D/DepthStencilState.hpp> // 深度テストと深度の書き込み設定
# include <Siv3D/DepthStencilStateBuilder.hpp> // 深度テストの比較条件や書き込みの有無を指定
# include <Siv3D/CompareFunction.hpp> // 深度テストやサンプリングに使う比較関数

// テクスチャのサンプリング
# include <Siv3D/SamplerState.hpp> // テクスチャの繰り返しや拡大縮小時の補間設定
# include <Siv3D/SamplerStateBuilder.hpp> // サンプラーの設定を項目ごとに指定
# include <Siv3D/TextureAddressMode.hpp> // テクスチャ座標が範囲外のときの処理
# include <Siv3D/TextureFilter.hpp> // 最近傍補間・線形補間などのフィルタリング
# include <Siv3D/SamplerBorderColor.hpp> // テクスチャの範囲外を参照したときの境界色

// 2D カメラ
# include <Siv3D/Camera2D.hpp> // マウスやキーボードで移動・ズームできるカメラ
# include <Siv3D/BasicCamera2D.hpp> // 中心座標と拡大率を直接指定するカメラ
# include <Siv3D/Camera2DControl.hpp> // カメラの操作方法・移動速度・ズーム範囲の設定
# include <Siv3D/Camera2DControlBuilder.hpp> // キー割り当てなどのカメラ操作設定を組み立てる

// シェーダーの作成
//# include <Siv3D/Shader.hpp>
# include <Siv3D/VertexShader.hpp> // 頂点シェーダーの作成と保持
# include <Siv3D/PixelShader.hpp> // ピクセルシェーダーの作成と保持
# include <Siv3D/ShaderStage.hpp> // 頂点・ピクセルのシェーダーステージ
# include <Siv3D/PlatformShaderDesc.hpp> // Windows 用 HLSL と macOS 用 MSL の設定をまとめて指定
# include <Siv3D/HLSL.hpp> // HLSL シェーダーの作成設定とコンパイル
# include <Siv3D/MSL.hpp> // Metal シェーダーの作成設定 [ToDo]

// 定数バッファとカスタムシェーダー
# include <Siv3D/ConstantBuffer.hpp> // シェーダーに渡す定数を格納する型付きバッファ
# include <Siv3D/IConstantBuffer.hpp> // 定数バッファの実装インタフェース
//# include <Siv3D/ConstantBufferBinding.hpp>
# include <Siv3D/ScopedCustomShader2D.hpp> // 2D 描画の頂点・ピクセルシェーダーを一時的に変更
# include <Siv3D/ScopedTexture2D.hpp> // 2D 描画のシェーダに補助テクスチャを一時的に設定
# include <Siv3D/ScopedConstantBuffer2D.hpp> // 2D 描画の定数バッファを一時的に設定
//# include <Siv3D/ScopedCustomShader3D.hpp>

// スクリーンキャプチャ
# include <Siv3D/ScreenCapture.hpp> // スクリーンショットの保存と画像の取得（RequestCurrentFrame・GetFrame）

////////////////////////////////////////////////////////////////
//
//	フォントとテキスト描画
//
////////////////////////////////////////////////////////////////

// フォントの読み込みと書体
# include <Siv3D/Font.hpp> // フォントの読み込み・フォールバックの追加・文字列の描画
# include <Siv3D/Typeface.hpp> // 日本語・ゲーム向け英数字・絵文字・アイコンなどの組み込み書体
# include <Siv3D/FontMethod.hpp> // ビットマップと MSDF の描画方式の選択
# include <Siv3D/FontOptions.hpp> // 書体のインデックス・太字・斜体などの設定
# include <Siv3D/FontFaceProperties.hpp> // 書体名・収録グリフ数・対応機能などの情報
# include <Siv3D/FontVariationAxis.hpp> // 可変フォントの軸の名前・値・範囲

// 文字列のレイアウトと装飾
# include <Siv3D/DrawableText.hpp> // 文字列の配置・描画と矩形内での折り返し・省略
# include <Siv3D/DrawableRichText.hpp> // 書式や画像を含む文章を位置・矩形指定で描画
# include <Siv3D/TextDrawOptions.hpp> // 矩形内でのテキストの文字サイズ・折り返し・省略の設定
# include <Siv3D/TextDrawResult.hpp> // 矩形内でのテキストの描画結果・配置領域・省略範囲
# include <Siv3D/TextIcon.hpp> // 文字に合わせて配置するアイコン画像・素材の差し替え
# include <Siv3D/RichText.hpp> // 書体・サイズ・色の異なる文字列とアイコンの連結、背景色・下線・取り消し線
# include <Siv3D/TextLine.hpp> // 横書き 1 行の字形と位置の取得・計測・描画
# include <Siv3D/TextLayout.hpp> // 複数行のテキストの折り返し・配置・計測・描画
# include <Siv3D/TextLayoutResult.hpp> // テキストの矩形内配置の計測結果
# include <Siv3D/ReadingDirection.hpp> // テキストを読む方向（横書き・縦書き・右から左）
# include <Siv3D/TextStyle.hpp> // MSDF 文字の輪郭・影・発光（Outline・Shadow・Glow）

// 絵文字とアイコン
# include <Siv3D/Emoji.hpp> // Unicode 絵文字の指定と画像化
# include <Siv3D/Icon.hpp> // アイコンの指定とビットマップ・MSDF 画像の生成

// グリフと字形データ
# include <Siv3D/Glyph.hpp> // 描画用のテクスチャを持つグリフ
# include <Siv3D/GlyphIndex.hpp> // フォント内のグリフを識別するインデックス
# include <Siv3D/GlyphInfo.hpp> // グリフの寸法・配置・送り幅
# include <Siv3D/ResolvedGlyph.hpp> // フォールバックを考慮したフォントとグリフのインデックス
# include <Siv3D/OutlineGlyph.hpp> // 字形の輪郭を表す点列
# include <Siv3D/PolygonGlyph.hpp> // 字形を表す多角形
# include <Siv3D/MeshGlyph.hpp> // 字形を押し出した立体メッシュ
# include <Siv3D/BitmapGlyph.hpp> // グリフのビットマップ画像
# include <Siv3D/MSDFGlyph.hpp> // 字形の輪郭までの符号付き距離を格納した MSDF 画像

// 文字ごとの描画エフェクト（TextEffect）
# include <Siv3D/ITextEffect.hpp> // グリフの描画をカスタマイズするインタフェース
# include <Siv3D/GlyphContext.hpp> // エフェクトに渡すグリフの位置・順番・総数
# include <Siv3D/TextEffect/BasicTextEffect.hpp> // 指定色でグリフを描画する基本エフェクト
# include <Siv3D/TextEffect/NoDraw.hpp> // 文字の配置を保ったままグリフの描画を省略
# include <Siv3D/TextEffect/VerticalGradient.hpp> // 文字の縦方向のグラデーション
# include <Siv3D/TextEffect/HorizontalGradient.hpp> // 文字の横方向のグラデーション
# include <Siv3D/TextEffect/HorizontalGradientHSV.hpp> // HSV 色空間での横方向のグラデーションと色相の補間
# include <Siv3D/TextEffect/QuadWarp.hpp> // グリフを四角形に合わせて変形
# include <Siv3D/TextEffect/FlipX.hpp> // グリフを左右反転して鏡文字を描画
# include <Siv3D/TextEffect/VerticalScale.hpp> // グリフを縦方向に拡大縮小
# include <Siv3D/TextEffect/Reflection.hpp> // 文字に反射像を追加

////////////////////////////////////////////////////////////////
//
//	GUI
//
////////////////////////////////////////////////////////////////

// SimpleGUI の関数
# include <Siv3D/SimpleGUI.hpp> // ボタン・チェックボックス・進捗表示（Button・CheckBox・ProgressBar）

// 状態を保持する GUI 部品
# include <Siv3D/SimpleGUI/SimpleButton.hpp> // ラベルや幅を変更できるボタン
# include <Siv3D/SimpleGUI/SimpleCheckBox.hpp> // チェック状態を保持するチェックボックス
# include <Siv3D/SimpleGUI/SimpleProgressBar.hpp> // 進捗率を表示するプログレスバー
# include <Siv3D/SimpleGUI/SimpleHueSlider.hpp> // 色相を選択するスライダー
# include <Siv3D/SimpleGUI/SimpleTooltip.hpp> // 説明文を重ねて表示するツールチップ
# include <Siv3D/SimpleGUI/SimpleDismissibleTooltip.hpp> // クリックで閉じられるツールチップ
# include <Siv3D/SimpleGUI/ISimpleGUIElement.hpp> // GUI 部品の更新・描画・入力処理の共通インタフェース
# include <Siv3D/SimpleGUI/SimpleGUILayer.hpp> // GUI の基本レイヤーとオーバーレイ

// テーマとスタイル
# include <Siv3D/Theme.hpp> // GUI の配色と形状をまとめたテーマ
# include <Siv3D/GUIColorStyle.hpp> // GUI 部品の状態に応じた配色
# include <Siv3D/GUIShapeStyle.hpp> // GUI 部品の寸法・余白・角丸などの設定

////////////////////////////////////////////////////////////////
//
//	描画エフェクト
//
////////////////////////////////////////////////////////////////

// エフェクトの管理
# include <Siv3D/EffectGroup.hpp> // 複数のエフェクトを登録して経過時間に応じて更新・描画
# include <Siv3D/IEffect.hpp> // EffectGroup に登録するエフェクトのインタフェース

// 軌跡
# include <Siv3D/Trail.hpp> // 時間とともに消える帯状の軌跡と描画設定（TrailStyle）
# include <Siv3D/TrailMotion.hpp> // 時刻の関数から一定周期で点を生成して軌跡を描画

// 2D パーティクル
# include <Siv3D/ParticleSystem2D.hpp> // 粒子の発生・更新・描画、発生源（ParticleEmitter2D）、絵柄と連番の選択（ParticleFrame2D）
# include <Siv3D/ParticleStyle2D.hpp> // 寿命に沿った粒子の色や大きさの変化（ParticleCurve）

////////////////////////////////////////////////////////////////
//
//	2D 物理演算
//
////////////////////////////////////////////////////////////////

// 剛体シミュレーション
# include <Siv3D/Physics2D.hpp> // 物理ワールド（P2World）・物体（P2Body）・衝突・ジョイント・空間検索を集約

# if SIV3D_PLATFORM(WINDOWS)

	# include <Siv3D/Windows/Libraries.hpp> // Windows 用の静的リンクライブラリ

# endif

# if (!defined(SIV3D_LIBRARY_BUILD) && !defined(NO_S3D_USING))

	using namespace s3d;
	using namespace std::literals;

# endif
