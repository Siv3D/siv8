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

////////////////////////////////////////////////////////////////
//
//	ユーティリティ
//
////////////////////////////////////////////////////////////////

// ライブラリのバージョン
# include <Siv3D/Version.hpp>

// プラットフォーム
# include <Siv3D/Platform.hpp>

// コンパイラのバージョン
# include <Siv3D/CompilerVersion.hpp>

// 基本型のエイリアス
# include <Siv3D/Types.hpp>

// コンセプト
# include <Siv3D/Concepts.hpp>

// レンジコンセプト
# include <Siv3D/RangeConcepts.hpp>

// Yes/No タグ
# include <Siv3D/YesNo.hpp>

// 定義済み Yes/No タグ
# include <Siv3D/PredefinedYesNo.hpp>

// 名前付き引数
# include <Siv3D/NamedParameter.hpp>

// 定義済み名前付き引数
# include <Siv3D/PredefinedNamedParameter.hpp>

// ユーティリティー
# include <Siv3D/Utility.hpp>

// 初期化リストのユーティリティ
# include <Siv3D/ListUtility.hpp>

// 最小値と最大値の取得
# include <Siv3D/MinMax.hpp>

// 1 バイトのデータを表現する型
# include <Siv3D/Byte.hpp>

// エンディアン変換
# include <Siv3D/Endian.hpp>

// ハッシュ関数
# include <Siv3D/Hash.hpp>

// スコープガード
# include <Siv3D/ScopeExit.hpp>

// リソースハンドルの RAII ラッパー
# include <Siv3D/UniqueResource.hpp>

// Null にならないことを表すポインタ型ラッパー
# include <Siv3D/NonNull.hpp>

// メモリ
# include <Siv3D/Memory.hpp>

// アライメント指定付きのメモリアロケータ
# include <Siv3D/AlignedAllocator.hpp>

// デマングル
# include <Siv3D/Demangle.hpp>

// SIMD
# include <Siv3D/SIMD.hpp>

// 所有権を持たない関数ラッパー
# include <Siv3D/FunctionRef.hpp>

////////////////////////////////////////////////////////////////
//
//	エラー
//
////////////////////////////////////////////////////////////////

// エラー型
# include <Siv3D/Error.hpp>

// パースエラー
# include <Siv3D/Error/ParseError.hpp>

// エンジン内部エラー
# include <Siv3D/Error/InternalEngineError.hpp>

////////////////////////////////////////////////////////////////
//
//	レンジとビュー
//
////////////////////////////////////////////////////////////////

// インデックスと要素をペアにしたビュー
# include <Siv3D/Indexed.hpp>

// ループの補助
# include <Siv3D/Step.hpp>

// ループの補助
# include <Siv3D/Step2D.hpp>

// ループの補助
# include <Siv3D/Step3D.hpp>

// ループの補助
# include <Siv3D/Zip.hpp>

////////////////////////////////////////////////////////////////
//
//	文字と文字列
//
////////////////////////////////////////////////////////////////

// 文字
# include <Siv3D/Char.hpp>

// 文字列ビュー
# include <Siv3D/StringView.hpp>

// 文字列
# include <Siv3D/String.hpp>

# include <Siv3D/StringViewRandom.hpp>
# include <Siv3D/StringViewAlgorithm.hpp>
# include <Siv3D/StringRandom.hpp>
# include <Siv3D/StringAlgorithm.hpp>

# include <Siv3D/NaturalSort.hpp>

// Unicode
# include <Siv3D/Unicode.hpp>

// Unicode の逐次変換
# include <Siv3D/UnicodeDecodeStatus.hpp>
# include <Siv3D/UnicodeConverter.hpp>

// アルファベットの大文字・小文字
# include <Siv3D/LetterCase.hpp>

// 正規表現のマッチ結果
# include <Siv3D/MatchResults.hpp>

// 正規表現
# include <Siv3D/RegExp.hpp>

// 実行ファイルに格納される文字列の難読化
# include <Siv3D/Obfuscation.hpp>

// Base64
# include <Siv3D/Base64Value.hpp>

////////////////////////////////////////////////////////////////
//
//	データ構造
//
////////////////////////////////////////////////////////////////

// オプショナル型
// 値とその有無を表します。
# include <Siv3D/Optional.hpp>

// 成功/失敗の結果型
// 成功時は値を、失敗時はエラーを保持します。
# include <Siv3D/Result.hpp>

// 動的配列（一次元）
# include <Siv3D/Array.hpp>
# include <Siv3D/ArrayRandom.hpp>
# include <Siv3D/ArrayAlgorithm.hpp>
# include <Siv3D/ArrayParallel.hpp>

// 動的配列（二次元）
# include <Siv3D/GridConnectivity.hpp>
# include <Siv3D/Grid.hpp>
# include <Siv3D/GridRect.hpp>

// 文字列ルックアップヘルパー
# include <Siv3D/HeterogeneousLookupHelper.hpp>

// B-tree セット
# include <Siv3D/BTreeSet.hpp>

// B-tree マップ
# include <Siv3D/BTreeMap.hpp>

// ハッシュセット
# include <Siv3D/HashSet.hpp>

// ハッシュマップ
# include <Siv3D/HashMap.hpp>

// kd 木
# include <Siv3D/KDTree.hpp>

// Disjoint-set (Union-find)
# include <Siv3D/DisjointSet.hpp>

// モートン順序
# include <Siv3D/Morton.hpp>

////////////////////////////////////////////////////////////////
//
//	並列・並行処理
//
////////////////////////////////////////////////////////////////

// スレッド
# include <Siv3D/Threading.hpp>

// 非同期タスクの状態
# include <Siv3D/AsyncTaskStatus.hpp>

// 非同期タスク
# include <Siv3D/AsyncTask.hpp>

// 子プロセス
# include <Siv3D/ChildProcess.hpp>

////////////////////////////////////////////////////////////////
//
//	文字列フォーマット
//
////////////////////////////////////////////////////////////////

// bool 型から文字列への変換
# include <Siv3D/BoolToString.hpp>

// 整数型から文字列への変換
# include <Siv3D/IntToString.hpp>
# include <Siv3D/IntFormatter.hpp>

// 浮動小数点数型から文字列への変換
# include <Siv3D/FloatToString.hpp>
# include <Siv3D/FloatFormatter.hpp>

// Format 用のデータ
# include <Siv3D/FormatData.hpp>

// 基本的なフォーマッタ
# include <Siv3D/Formatter.hpp>

// エスケープフォーマッタ
# include <Siv3D/EscapedFormatter.hpp>

// 配列のフォーマッタ
# include <Siv3D/RangeFormatter.hpp>

// タプルのフォーマッタ
# include <Siv3D/TupleFormatter.hpp>

// マップのフォーマッタ
# include <Siv3D/MapFormatter.hpp>

// フォーマット
# include <Siv3D/Format.hpp>

// フォーマットリテラル
# include <Siv3D/FormatLiteral.hpp>
# include <Siv3D/FormatLiteralObject.hpp>
# include <Siv3D/FmtHelper.hpp>
# include <Siv3D/FmtExtension.hpp>
# include <Siv3D/FmtOptional.hpp>

// フォーマットユーティリティ
# include <Siv3D/FormatUtility.hpp>

// 桁区切り
# include <Siv3D/ThousandSeparate.hpp>

// パーセントエンコーディング
# include <Siv3D/PercentEncode.hpp>

////////////////////////////////////////////////////////////////
//
//	文字列パーサ
//
////////////////////////////////////////////////////////////////

// パースエラーの原因
# include <Siv3D/ParseErrorReason.hpp>

// 文字列 → bool 変換
# include <Siv3D/ParseBool.hpp>
# include <Siv3D/ParseBoolExtended.hpp>

// 文字列 → 整数 変換
# include <Siv3D/ParseInt.hpp>

// 文字列 → 浮動小数点数 変換
# include <Siv3D/ParseFloat.hpp>

// 文字列 → 値 変換
# include <Siv3D/Parse.hpp>

////////////////////////////////////////////////////////////////
//
//	数値
//
////////////////////////////////////////////////////////////////

// 数値のプロパティ
# include <Siv3D/Number.hpp>

// 128-bit 整数
# include <Siv3D/Int128.hpp>

// 多倍長整数
# include <Siv3D/BigInt.hpp>

// 多倍長浮動小数点数（10 進 100 桁の精度）
# include <Siv3D/BigFloat.hpp>

// 半精度浮動小数点数
# include <Siv3D/HalfFloat.hpp>

// 浮動小数点数型の共通型
# include <Siv3D/CommonFloat.hpp>

////////////////////////////////////////////////////////////////
//
//	時刻と時間
//
////////////////////////////////////////////////////////////////

// 時間の表現
# include <Siv3D/Duration.hpp>

// 周波数
# include <Siv3D/Hertz.hpp>

// 曜日
# include <Siv3D/DayOfWeek.hpp>

// 日付
# include <Siv3D/Date.hpp>

// 日付と時刻
# include <Siv3D/DateTime.hpp>

// 時間
# include <Siv3D/Time.hpp>

////////////////////////////////////////////////////////////////
//
//	タイマー
//
////////////////////////////////////////////////////////////////

// タイムポイント提供インタフェース
# include <Siv3D/ISteadyClock.hpp>

// 経過時間の計測
# include <Siv3D/Stopwatch.hpp>

// カウントダウンタイマー
# include <Siv3D/Timer.hpp>

////////////////////////////////////////////////////////////////
//
//	プロファイラー
//
////////////////////////////////////////////////////////////////

# include <Siv3D/FrameMetrics.hpp>

// プロファイラー
# include <Siv3D/Profiler.hpp>

// 処理にかかった時間の測定
# include <Siv3D/MillisecClock.hpp>

// 処理にかかった時間の測定
# include <Siv3D/MicrosecClock.hpp>

// ハードウェアカウンターによる経過ティック数の測定
# include <Siv3D/HardwareTickClock.hpp>

////////////////////////////////////////////////////////////////
//
//	ファイル I/O
//
////////////////////////////////////////////////////////////////

// バイナリ入出力の値型
# include <Siv3D/BinaryIOValue.hpp>

// IReader インタフェース
# include <Siv3D/IReader.hpp>

// IWriter インタフェース
# include <Siv3D/IWriter.hpp>

// 特殊フォルダ
# include <Siv3D/SpecialFolder.hpp>

// ファイルコピーオプション
# include <Siv3D/FileCopyOption.hpp>

// ファイルとディレクトリ
# include <Siv3D/FileSystem.hpp>

// リソースファイルの管理
# include <Siv3D/Resource.hpp>

// ファイル操作のイベント
# include <Siv3D/FileChangeAction.hpp>

// 変更されたファイルの情報
# include <Siv3D/FileChange.hpp>

// ファイルとディレクトリの変更の監視
# include <Siv3D/DirectoryWatcher.hpp>

// 所有権を持たない、メモリ範囲への IReader インタフェース
# include <Siv3D/MemoryViewReader.hpp>

// メモリ範囲への IReader インタフェース
# include <Siv3D/MemoryReader.hpp>

// マップされた読み込み専用メモリ
# include <Siv3D/MappedMemoryView.hpp>

// 読み込み専用メモリマップトファイル
# include <Siv3D/ReadOnlyMemoryMappedFile.hpp>

// マップされた書き込み可能なメモリ
# include <Siv3D/MutableMappedMemoryView.hpp>

// 書き込み可能なメモリマップトファイル
# include <Siv3D/MemoryMappedFile.hpp>

// メモリ上のバッファ
# include <Siv3D/Blob.hpp>

// 書き込み用バッファ
# include <Siv3D/MemoryWriter.hpp>

// ファイルオープンモード / File open mode
# include <Siv3D/FileWriteMode.hpp>

// 読み込み専用バイナリファイル
# include <Siv3D/BinaryFileReader.hpp>

// 書き込み専用バイナリファイル
# include <Siv3D/BinaryFileWriter.hpp>

// アーカイブファイルからの読み込み
//# include <Siv3D/ArchivedFileReader.hpp>

// アーカイブファイル
//# include <Siv3D/FileArchive.hpp>

////////////////////////////////////////////////////////////////
//
//	暗号法
//
////////////////////////////////////////////////////////////////

// MD5 ハッシュ
# include <Siv3D/MD5Value.hpp>

// 暗号化
//# include <Siv3D/Crypto.hpp>

////////////////////////////////////////////////////////////////
//
//	データ圧縮
//
////////////////////////////////////////////////////////////////

//// zlib 方式による可逆圧縮
//# include <Siv3D/Zlib.hpp>

// Zstandard 方式による可逆圧縮
# include <Siv3D/Compression.hpp>

//// ZIP 圧縮ファイルの読み込み
//# include <Siv3D/ZIPReader.hpp>
//
//// ZIP 圧縮ファイルの書き出し
////# include <Siv3D/ZIPWriter.hpp>

////////////////////////////////////////////////////////////////
//
//	テキストファイル
//
////////////////////////////////////////////////////////////////

// 文字列エンコード
# include <Siv3D/TextEncoding.hpp>

// 読み込み専用テキストファイル
# include <Siv3D/TextFileReader.hpp>

// 書き込み専用テキストファイル
# include <Siv3D/TextFileWriter.hpp>

////////////////////////////////////////////////////////////////
//
//	JSON ファイル
//
////////////////////////////////////////////////////////////////

// JSON の値の種類
# include <Siv3D/JSONValueType.hpp>

// JSON データの読み書き
# include <Siv3D/JSON.hpp>
# include <Siv3D/JSONIterator.hpp>
# include <Siv3D/JSONPointer.hpp> // ToDo

//// JSON データの検証
//# include <Siv3D/JSONValidator.hpp>

# include <Siv3D/JSONSerialization.hpp>

////////////////////////////////////////////////////////////////
//
//	INI ファイル
//
////////////////////////////////////////////////////////////////

// INI データの読み書き
# include <Siv3D/INIReadOptions.hpp>
# include <Siv3D/INIWriteOptions.hpp>
# include <Siv3D/INIParseErrorCode.hpp>
# include <Siv3D/INIParseErrorReason.hpp>
# include <Siv3D/INIDuplicatePolicy.hpp>
# include <Siv3D/INI.hpp>
# include <Siv3D/INIItem.hpp>
# include <Siv3D/INISection.hpp>

////////////////////////////////////////////////////////////////
//
//	CSV ファイル
//
////////////////////////////////////////////////////////////////

// CSV データの読み書き

# include <Siv3D/CSVReadOptions.hpp>
# include <Siv3D/CSVWriteOptions.hpp>
# include <Siv3D/CSVParseErrorCode.hpp>
# include <Siv3D/CSVParseErrorReason.hpp>
# include <Siv3D/CSV.hpp>

////////////////////////////////////////////////////////////////
//
//	TOML ファイル
//
////////////////////////////////////////////////////////////////

# include <Siv3D/TOMLValueType.hpp>

# include <Siv3D/TOMLParseErrorReason.hpp>

// TOML ファイルの読み込み
# include <Siv3D/TOML.hpp>

////////////////////////////////////////////////////////////////
//
//	XML ファイル
//
////////////////////////////////////////////////////////////////

//// XML ファイルの読み込み
//# include <Siv3D/XMLReader.hpp>

////////////////////////////////////////////////////////////////
//
//	HTML ファイル
//
////////////////////////////////////////////////////////////////

//// HTML ファイルの書き出し
//# include <Siv3D/HTMLWriter.hpp>

////////////////////////////////////////////////////////////////
//
//	GeoJSON ファイル
//
////////////////////////////////////////////////////////////////

//// GeoJSON ファイルの読み込み
//# include <Siv3D/GeoJSON.hpp>

////////////////////////////////////////////////////////////////
//
//	ログ出力
//
////////////////////////////////////////////////////////////////

// ログの種類
# include <Siv3D/LogLevel.hpp>

// ロガー
# include <Siv3D/Logger.hpp>
# include <Siv3D/LoggerBuffer.hpp>

// ライセンス情報
# include <Siv3D/LicenseInfo.hpp>

// ライセンス出力の管理
# include <Siv3D/LicenseManager.hpp>

////////////////////////////////////////////////////////////////
//
//	数学
//
////////////////////////////////////////////////////////////////

// 数学定数
# include <Siv3D/MathConstants.hpp>

// カハンの加算アルゴリズム
# include <Siv3D/KahanSummation.hpp>

// 数学関数
# include <Siv3D/Math.hpp>

// 精度を落とした高速な数学関数
# include <Siv3D/FastMath.hpp>

// 四分円の単位ベクトルテーブル
# include <Siv3D/QuarterArcTable.hpp>

// 補間
# include <Siv3D/Interpolation.hpp>

// 補間の補助
# include <Siv3D/Smooth.hpp>

// イージング関数
# include <Siv3D/Easing.hpp>

//// イージングによる往復
//# include <Siv3D/EasingAB.hpp>

// トランジション
# include <Siv3D/Transition.hpp>

// 進捗とフェード
# include <Siv3D/Timing.hpp>

// キーフレームによる補間
# include <Siv3D/KeyframeTrack.hpp>

// 周期関数
# include <Siv3D/Periodic.hpp>

// Poisson Disk 2D
# include <Siv3D/PoissonDiskSampler2D.hpp>

// SIMD 演算
# include <Siv3D/SIMDMath.hpp>

// SIMD 対応 Float4
# include <Siv3D/SimdFloat4.hpp>

// 数式パーサ
# include <Siv3D/MathParser.hpp>

//// 統計
//# include <Siv3D/Statistics.hpp>
//
// 素数判定
# include <Siv3D/IsPrime.hpp>

# include <Siv3D/PolynomialRoots.hpp>
# include <Siv3D/PolynomialSolver.hpp>

////////////////////////////////////////////////////////////////
//
//	色
//
////////////////////////////////////////////////////////////////

// 色
# include <Siv3D/Colors.hpp>

// 色 (uint8 x 4)
# include <Siv3D/Color.hpp>

// 色 (double * 4)
# include <Siv3D/ColorF.hpp>

// HSV カラー
# include <Siv3D/HSV.hpp>

// 色定数
# include <Siv3D/Palette.hpp>

// カラーマップ用のカラースケール
# include <Siv3D/ColormapType.hpp>

// カラーマップ
# include <Siv3D/Colormap.hpp>

////////////////////////////////////////////////////////////////
//
//	模様
//
////////////////////////////////////////////////////////////////

# include <Siv3D/Pattern/PatternType.hpp>

# include <Siv3D/Pattern/PatternParameters.hpp>

# include <Siv3D/Pattern/PolkaDot.hpp>

# include <Siv3D/Pattern/Halftone.hpp>

# include <Siv3D/Pattern/Stripe.hpp>

# include <Siv3D/Pattern/Wave.hpp>

# include <Siv3D/Pattern/Ripple.hpp>

# include <Siv3D/Pattern/Burst.hpp>

# include <Siv3D/Pattern/Weave.hpp>

# include <Siv3D/Pattern/Truchet.hpp>

# include <Siv3D/Pattern/Grid.hpp>

# include <Siv3D/Pattern/DashedGrid.hpp>

# include <Siv3D/Pattern/Checker.hpp>

# include <Siv3D/Pattern/Triangle.hpp>

# include <Siv3D/Pattern/HexGrid.hpp>

////////////////////////////////////////////////////////////////
//
//	乱数と分布
//
////////////////////////////////////////////////////////////////

// 非決定的乱数生成器
# include <Siv3D/HardwareRNG.hpp>

// 擬似乱数発生器
# include <Siv3D/PRNG.hpp>

// 乱数の分布
# include <Siv3D/Distribution.hpp>

// 離散確率分布
# include <Siv3D/DiscreteDistribution.hpp>

// 乱数
# include <Siv3D/Random.hpp>

// シャッフル
# include <Siv3D/Shuffle.hpp>

// ランダムな選択
# include <Siv3D/Choice.hpp>

// ランダムな時間
# include <Siv3D/RandomDuration.hpp>

// ランダムな角度の作成
# include <Siv3D/RandomAngle.hpp>

// ランダムな Point の作成
# include <Siv3D/RandomPoint.hpp>

// ランダムな Vec2 の作成
# include <Siv3D/RandomVec2.hpp>

// ランダムな Vec3 の作成
# include <Siv3D/RandomVec3.hpp>

// ランダムな Vec4 の作成
# include <Siv3D/RandomVec4.hpp>

// ランダムな色の作成
# include <Siv3D/RandomColor.hpp>

//// ランダムなサンプリング
# include <Siv3D/Sample.hpp>

// Improved Perlin ノイズ
# include <Siv3D/PerlinNoise.hpp>

////////////////////////////////////////////////////////////////
//
//	2D 図形
//
////////////////////////////////////////////////////////////////

# include <Siv3D/Anchor.hpp>

// ベクトル
# include <Siv3D/PointsAndVectors.hpp>

// 整数の 2 次元ベクトル
# include <Siv3D/Point.hpp>

// 整数の 3 次元ベクトル
# include <Siv3D/Point3D.hpp> // ToDo

// 2 次元ベクトル
# include <Siv3D/Vector2D.hpp>

// 3 次元ベクトル
# include <Siv3D/Vector3D.hpp> // ToDo

// 4 次元ベクトル
# include <Siv3D/Vector4D.hpp> // ToDo

// 2D 描画の頂点
# include <Siv3D/Vertex2D.hpp>

// 円座標
# include <Siv3D/Circular.hpp>

// オフセット付き円座標
# include <Siv3D/OffsetCircular.hpp>

// 円柱座標
# include <Siv3D/Cylindrical.hpp>

// 球面座標
# include <Siv3D/Spherical.hpp>

// 3x2 行列
# include <Siv3D/Mat3x2.hpp>

// 3x3 行列
# include <Siv3D/Mat3x3.hpp>

// クォータニオン
# include <Siv3D/Quaternion.hpp>

// 4x4 行列
# include <Siv3D/Mat4x4.hpp>

# include <Siv3D/PointsPerCircle.hpp>

# include <Siv3D/CurveQuality.hpp>

// 2D 図形コレクション
# include <Siv3D/2DShapes.hpp> // ToDo

// 線端のスタイル
# include <Siv3D/LineCap.hpp>

# include <Siv3D/LinePattern.hpp>

// 線のスタイル
# include <Siv3D/LineStyle.hpp>

// ばねの形状
# include <Siv3D/SpringStyle.hpp>

// 円形の破線のスタイル
# include <Siv3D/CircularDashStyle.hpp>

// 長方形の破線のスタイル
# include <Siv3D/RectangularDashStyle.hpp>

// 線分
# include <Siv3D/Line.hpp>

// 長方形 (int32)
# include <Siv3D/Rect.hpp> 

// 長方形 (double)
# include <Siv3D/RectF.hpp>

// 円
# include <Siv3D/Circle.hpp>

// 楕円
# include <Siv3D/Ellipse.hpp>

# include <Siv3D/SuperEllipse.hpp>

// 三角形
# include <Siv3D/Triangle.hpp>

// 凸四角形
# include <Siv3D/Quad.hpp>

// 角丸長方形
# include <Siv3D/RoundRect.hpp>

// 多角形の検証結果
# include <Siv3D/PolygonFailureType.hpp>

// 多角形
# include <Siv3D/Polygon.hpp>

// 複数の多角形
# include <Siv3D/MultiPolygon.hpp>

// 点の集合（とそれをつないで表現される線分）
# include <Siv3D/LineString.hpp> // ToDo

# include <Siv3D/BezierCurves.hpp>

// 2 次ベジェ曲線
# include <Siv3D/Bezier2.hpp>

# include <Siv3D/Bezier2Walker.hpp>

// 3 次ベジェ曲線
# include <Siv3D/Bezier3.hpp>

# include <Siv3D/Bezier3Walker.hpp>

# include <Siv3D/Spline.hpp>

// 複数区間の曲線と距離による検索
# include <Siv3D/CatmullRomParameterization.hpp>
# include <Siv3D/DistanceMode.hpp>
# include <Siv3D/SplineLocation.hpp>
# include <Siv3D/SplineClosestPoint2D.hpp>
# include <Siv3D/Spline2D.hpp>
# include <Siv3D/Spline2DMeasure.hpp>

// 左・上・右・下の各辺の座標を float 型で持つ長方形
# include <Siv3D/FloatRect.hpp>

// float 型の四角形
# include <Siv3D/FloatQuad.hpp>

# include <Siv3D/JoinStyle.hpp>

# include <Siv3D/TriangleIndex.hpp>

# include <Siv3D/TriangleIndex32.hpp>

// 2D 形状コレクション
# include <Siv3D/Shape2D.hpp>

# include <Siv3D/Mesh2D.hpp>

# include <Siv3D/Ray2D.hpp>

# include <Siv3D/RaycastHit2D.hpp>

// 2D 幾何
# include <Siv3D/Geometry2D/BoundingRect.hpp>
# include <Siv3D/Geometry2D/ClosestPoints2D.hpp>
# include <Siv3D/Geometry2D/ComposePolygons.hpp>
# include <Siv3D/Geometry2D/Contains.hpp>
# include <Siv3D/Geometry2D/ConvexHull.hpp>
# include <Siv3D/Geometry2D/DiscreteDistance.hpp>
# include <Siv3D/Geometry2D/Distance.hpp>
# include <Siv3D/Geometry2D/Intersects.hpp>
# include <Siv3D/Geometry2D/IntersectsAt.hpp>
# include <Siv3D/Geometry2D/IsClockwise.hpp>
# include <Siv3D/Geometry2D/Jitter.hpp>
# include <Siv3D/Geometry2D/JitterEndpointMode.hpp>
# include <Siv3D/Geometry2D/JitterEndpointSettings.hpp>
# include <Siv3D/Geometry2D/JitterSettings.hpp>
# include <Siv3D/Geometry2D/PointContainment.hpp>
# include <Siv3D/Geometry2D/PoleOfInaccessibility.hpp>
# include <Siv3D/Geometry2D/PolygonBoolean.hpp>
# include <Siv3D/Geometry2D/Raycast.hpp>
# include <Siv3D/Geometry2D/SignedDistance.hpp>
# include <Siv3D/Geometry2D/Overlaps.hpp>
# include <Siv3D/Geometry2D/SmallestEnclosingCircle.hpp>

// 長方形詰込み
# include <Siv3D/RectanglePack.hpp>



// 平面分割

# include <Siv3D/VoronoiCell.hpp>
# include <Siv3D/Subdivision2D.hpp>

////////////////////////////////////////////////////////////////
//
//	システム
//
////////////////////////////////////////////////////////////////

// ユーザー情報
# include <Siv3D/UserInfo.hpp>

// 環境変数
# include <Siv3D/EnvironmentVariable.hpp>

// コマンドライン引数
# include <Siv3D/CommandLine.hpp>

// CPU 情報
# include <Siv3D/CPUInfo.hpp>

// 画面解像度の定数
# include <Siv3D/DisplayResolution.hpp>

// モニターの情報
# include <Siv3D/MonitorInfo.hpp>

// ユーザアクション
# include <Siv3D/UserAction.hpp>

// システム
# include <Siv3D/System.hpp> // ToDo

// クリップボード
# include <Siv3D/Clipboard.hpp>

// ドライブの種類
# include <Siv3D/DriveType.hpp>

// ドライブの情報
# include <Siv3D/DriveInfo.hpp>

// UUID
# include <Siv3D/UUIDValue.hpp>

// Web ブラウザアプリ
# include <Siv3D/BrowserApp.hpp>

////////////////////////////////////////////////////////////////
//
//	コンソール入出力
//
////////////////////////////////////////////////////////////////

// コンソール入出力
# include <Siv3D/Console.hpp>
# include <Siv3D/ConsoleBuffer.hpp>

////////////////////////////////////////////////////////////////
//
//	ネットワーク
//
////////////////////////////////////////////////////////////////

// Twitter
# include <Siv3D/Twitter.hpp>

// IPv4 アドレス
# include <Siv3D/IPv4Address.hpp>

// IPv4 エンドポイント
# include <Siv3D/IPv4Endpoint.hpp>

// ネットワーク
# include <Siv3D/Network.hpp>

////////////////////////////////////////////////////////////////
//
//	TCP 通信
//
////////////////////////////////////////////////////////////////

//// TCP 通信のエラー
//# include <Siv3D/TCPError.hpp>
//
//// TCP サーバ
//# include <Siv3D/TCPServer.hpp>
//
//// TCP クライアント
//# include <Siv3D/TCPClient.hpp>

////////////////////////////////////////////////////////////////
//
//	OSC 通信
//
////////////////////////////////////////////////////////////////

// OSC 型タグ
# include <Siv3D/OSCTypeTag.hpp>

// OSC 送信メッセージ
# include <Siv3D/OSCMessage.hpp>

// OSC 送信クラス
# include <Siv3D/OSCSender.hpp>

// OSC 受信メッセージの引数
# include <Siv3D/OSCArgument.hpp>

// OSC 受信メッセージ
# include <Siv3D/OSCReceivedMessage.hpp>

// OSC 受信クラス
# include <Siv3D/OSCReceiver.hpp>

////////////////////////////////////////////////////////////////
//
//	HTTP 通信
//
////////////////////////////////////////////////////////////////

// URL
# include <Siv3D/URL.hpp>

# include <Siv3D/HTTPStatusCode.hpp>

//# include <Siv3D/HTTPResponse.hpp>
//
//# include <Siv3D/HTTPAsyncStatus.hpp>
//
//# include <Siv3D/HTTPProgress.hpp>
//
//# include <Siv3D/AsyncHTTPTask.hpp>
//
//// シンプルな HTTP 通信ライブラリ
//# include <Siv3D/SimpleHTTP.hpp>

////////////////////////////////////////////////////////////////
//
//	シリアル通信
//
////////////////////////////////////////////////////////////////

// シリアルポートの情報
# include <Siv3D/SerialPortInfo.hpp>

// シリアル通信
# include <Siv3D/Serial.hpp>

////////////////////////////////////////////////////////////////
//
//	パイプ
//
////////////////////////////////////////////////////////////////

// パイプ通信
# include <Siv3D/ChildProcessPipe.hpp>

////////////////////////////////////////////////////////////////
//
//	ウィンドウ
//
////////////////////////////////////////////////////////////////

// ウィンドウスタイル
# include <Siv3D/WindowStyle.hpp>

// ウィンドウステート
# include <Siv3D/WindowState.hpp>

// ウィンドウ
# include <Siv3D/Window.hpp> // ToDo

////////////////////////////////////////////////////////////////
//
//	ダイアログ
//
////////////////////////////////////////////////////////////////

// ファイルダイアログのフィルタ
# include <Siv3D/FileDialogFilter.hpp>

# include <Siv3D/OpenFileDialogOptions.hpp>

# include <Siv3D/SaveFileDialogOptions.hpp>

# include <Siv3D/SelectFolderDialogOptions.hpp>

// ファイルダイアログ
# include <Siv3D/Dialog.hpp>

////////////////////////////////////////////////////////////////
//
//	電源の状態
//
////////////////////////////////////////////////////////////////

# include <Siv3D/ExternalPowerStatus.hpp>

# include <Siv3D/BatteryChargeStatus.hpp>

# include <Siv3D/PowerStatus.hpp>

////////////////////////////////////////////////////////////////
//
//	文章読み上げ
//
////////////////////////////////////////////////////////////////

//// 言語コード
//# include <Siv3D/LanguageCode.hpp>

// 文章読み上げ
# include <Siv3D/TextToSpeech.hpp>

//// 文章読み上げオブジェクト
//# include <Siv3D/Say.hpp>
//
//// KlattTTS のパラメータ
//# include <Siv3D/KlattTTSParameters.hpp>
//
//// Klatt 方式による音声読み上げ
//# include <Siv3D/KlattTTS.hpp>

////////////////////////////////////////////////////////////////
//
//	ドラッグ & ドロップ
//
////////////////////////////////////////////////////////////////

// ドラッグするアイテムの種類
# include <Siv3D/DragDropItemType.hpp>

// ドラッグの状態
# include <Siv3D/DragStatus.hpp>

// ドロップされたファイルパスの情報
# include <Siv3D/DroppedFilePath.hpp>

// ドロップされたテキストの情報
# include <Siv3D/DroppedText.hpp>

// ドラッグ＆ドロップ
# include <Siv3D/DragDrop.hpp>

////////////////////////////////////////////////////////////////
//
//	メッセージボックス
//
////////////////////////////////////////////////////////////////

// メッセージボックスの結果
# include <Siv3D/MessageBoxResult.hpp>

// メッセージボックスのスタイル
# include <Siv3D/MessageBoxStyle.hpp>

// メッセージボックス
# include <Siv3D/MessageBox.hpp> // ToDo

////////////////////////////////////////////////////////////////
//
//	通知
//
////////////////////////////////////////////////////////////////

# include <Siv3D/NotificationAvailability.hpp>
# include <Siv3D/NotificationActionCategory.hpp>
# include <Siv3D/NotificationRequest.hpp>
# include <Siv3D/NotificationResponseType.hpp>
# include <Siv3D/NotificationResponse.hpp>
# include <Siv3D/Notifications.hpp>

////////////////////////////////////////////////////////////////
//
//	画像処理
//
////////////////////////////////////////////////////////////////

// 画像のフォーマット
# include <Siv3D/ImageFormat.hpp>

// ピクセルフォーマット
# include <Siv3D/ImagePixelFormat.hpp>

// 画像の情報
# include <Siv3D/ImageInfo.hpp>

//// ピクセルアドレスモード
//# include <Siv3D/ImageAddressMode.hpp>
//
//// 境界線の種類
//# include <Siv3D/BorderType.hpp>
//
//// 適応的閾値処理の手法
//# include <Siv3D/AdaptiveThresholdMethod.hpp>
//
//// 塗りつぶし処理の境界処理手法
//# include <Siv3D/FloodFillConnectivity.hpp>
//
//// 拡大縮小時の補間アルゴリズム
//# include <Siv3D/InterpolationAlgorithm.hpp>
//
//// エッジ保持フィルタ
//# include <Siv3D/EdgePreservingFilterType.hpp>
//
//// ボックスフィルタ
//# include <Siv3D/BoxFilterSize.hpp>

// 画像
# include <Siv3D/Image.hpp> // ToDo
# include <Siv3D/ImageView.hpp>
# include <Siv3D/MutableImageView.hpp>

// 追加の画像処理
# include <Siv3D/ImageProcessing.hpp>

# include <Siv3D/ImagePixel.hpp>
# include <Siv3D/ImageDraw.hpp>

//// カスケード分類器
//# include <Siv3D/CascadeClassifier.hpp>
//
//// 画像の関心領域
//# include <Siv3D/ImageROI.hpp>
//
//// 背景抽出のフラグ
//# include <Siv3D/GrabCutClass.hpp>
//
//// 背景抽出
//# include <Siv3D/GrabCut.hpp>

////////////////////////////////////////////////////////////////
//
//	画像形式
//
////////////////////////////////////////////////////////////////

// 画像デコーダのインタフェース
# include <Siv3D/IImageDecoder.hpp>

// 画像エンコーダのインタフェース
# include <Siv3D/IImageEncoder.hpp>

// 画像デコーダ
# include <Siv3D/ImageDecoder.hpp>

// 画像エンコーダ
# include <Siv3D/ImageEncoder.hpp>

// PNG 画像フィルタ
# include <Siv3D/PNGFilter.hpp>

// アニメーション画像フレーム
# include <Siv3D/AnimatedImageFrame.hpp>

// アニメーション画像情報
# include <Siv3D/AnimatedImageInfo.hpp>

// アニメーション画像
# include <Siv3D/AnimatedImage.hpp>

// アニメーション画像のデコード設定
# include <Siv3D/AnimatedImageDecodeOptions.hpp>

// アニメーション画像のデコードエラー
# include <Siv3D/AnimatedImageDecodeError.hpp>

// アニメーション画像のストリーム読み込み状態
# include <Siv3D/AnimatedImageReadStatus.hpp>

// アニメーション画像のデコード結果
# include <Siv3D/AnimatedImageDecodeResult.hpp>

// アニメーション画像のストリーム読み込み結果
# include <Siv3D/AnimatedImageReadResult.hpp>

// アニメーション画像デコーダ
# include <Siv3D/AnimatedImageDecoder.hpp>

// アニメーション画像ストリームリーダー
# include <Siv3D/AnimatedImageReader.hpp>

// PNG 画像
# include <Siv3D/ImageFormat/PNGDecoder.hpp>
# include <Siv3D/ImageFormat/PNGEncoder.hpp>

// JPEG 画像
# include <Siv3D/ImageFormat/JPEGDecoder.hpp>
# include <Siv3D/ImageFormat/JPEGEncoder.hpp>

// EXIF
# include <Siv3D/Exif.hpp>

// BMP 画像
# include <Siv3D/ImageFormat/BMPDecoder.hpp>
# include <Siv3D/ImageFormat/BMPEncoder.hpp>

//# include <Siv3D/WebPMethod.hpp>
//# include <Siv3D/ImageFormat/WebPDecoder.hpp>
//# include <Siv3D/ImageFormat/WebPEncoder.hpp>
//
# include <Siv3D/ImageFormat/GIFDecoder.hpp>
//# include <Siv3D/ImageFormat/GIFEncoder.hpp>
//
//# include <Siv3D/ImageFormat/TIFFDecoder.hpp>
////# include <Siv3D/ImageFormat/TIFFEncoder.hpp>

// BCn 画像
# include <Siv3D/BC7Preset.hpp>
# include <Siv3D/BCnData.hpp>
# include <Siv3D/ImageFormat/BCnDecoder.hpp>
# include <Siv3D/ImageFormat/BCnEncoder.hpp>

// SVG 画像
# include <Siv3D/SVG.hpp>
# include <Siv3D/ImageFormat/SVGDecoder.hpp>

//# include <Siv3D/PPMType.hpp>
//# include <Siv3D/ImageFormat/PPMDecoder.hpp>
//# include <Siv3D/ImageFormat/PPMEncoder.hpp>

// TGA 画像
# include <Siv3D/ImageFormat/TGADecoder.hpp>
# include <Siv3D/ImageFormat/TGAEncoder.hpp>

//// アニメーション GIF の書き出し
//# include <Siv3D/AnimatedGIFWriter.hpp>
//
////# include <Siv3D/ImageFormat/JPEG2000Decoder.hpp>
////# include <Siv3D/ImageFormat/JPEG2000Encoder.hpp>







///////////////////////////////////////////////////////////////
//
//	PDF
//
////////////////////////////////////////////////////////////////

# include <Siv3D/PDFRenderOptions.hpp>
# include <Siv3D/PDFLinkInfo.hpp>
# include <Siv3D/RenderedPDFPage.hpp>
# include <Siv3D/PDFDocument.hpp>










////////////////////////////////////////////////////////////////
//
//	入力デバイス
//
////////////////////////////////////////////////////////////////

// マウスカーソルのスタイル
# include <Siv3D/CursorStyle.hpp>

// マウスカーソル
# include <Siv3D/Cursor.hpp>

// ボタンの押下状態
# include <Siv3D/InputState.hpp>

// 入力デバイスの種類
# include <Siv3D/InputDeviceType.hpp>

// 入力ボタンの表現
# include <Siv3D/InputTypes.hpp>
# include <Siv3D/Input.hpp>
# include <Siv3D/InputCombination.hpp>
# include <Siv3D/InputGroup.hpp>

// キーボード
# include <Siv3D/Keyboard.hpp>

// マウス
# include <Siv3D/Mouse.hpp>

//// ゲームパッドの情報
//# include <Siv3D/GamepadInfo.hpp>
//
//// ゲームパッド
//# include <Siv3D/Gamepad.hpp>
//
//// Joy-Con
//# include <Siv3D/JoyCon.hpp>
//
//// Pro コントローラー
//# include <Siv3D/ProController.hpp>
//
//// デッドゾーン
//# include <Siv3D/DeadZone.hpp>
//
//// XInput コントローラの振動
//# include <Siv3D/XInputVibration.hpp>
//
//// XInput コントローラ
//# include <Siv3D/XInput.hpp>

// ペンタブレット
# include <Siv3D/PenCapabilities.hpp>
# include <Siv3D/PenState.hpp>
# include <Siv3D/Pentablet.hpp>

//// Leap デバイス
//# include <Siv3D/Leap.hpp>


# include <Siv3D/AssetID.hpp>
# include <Siv3D/AssetIDWrapper.hpp>
# include <Siv3D/AssetHandle.hpp>



////////////////////////////////////////////////////////////////
//
//	テクスチャ
//
////////////////////////////////////////////////////////////////

# include <Siv3D/TexturePixelFormat.hpp>

# include <Siv3D/TextureFormat.hpp>

# include <Siv3D/TextureDescBuilder.hpp>
# include <Siv3D/TextureDesc.hpp>


# include <Siv3D/Texture.hpp>
# include <Siv3D/TextureRegion.hpp>
# include <Siv3D/TexturedQuad.hpp>
# include <Siv3D/TexturedCircle.hpp>
# include <Siv3D/TexturedRoundRect.hpp>
# include <Siv3D/NinePatch.hpp>

// 動的テクスチャ
# include <Siv3D/DynamicTexture.hpp>
# include <Siv3D/RenderTexture.hpp>
# include <Siv3D/RenderTextureOps.hpp>
# include <Siv3D/MSRenderTexture.hpp>

// 色描画先の共有ハンドル
# include <Siv3D/ColorRenderTarget.hpp>
# include <Siv3D/GlowLayer2D.hpp>



////////////////////////////////////////////////////////////////
//
//	シェーダー
//
////////////////////////////////////////////////////////////////

//// シェーダ
//# include <Siv3D/Shader.hpp>

// HLSL
# include <Siv3D/HLSL.hpp>

// MSL (Metal Shading Language)
# include <Siv3D/MSL.hpp> // ToDo

// プラットフォーム別のシェーダ作成情報
# include <Siv3D/PlatformShaderDesc.hpp>

// シェーダステージ
# include <Siv3D/ShaderStage.hpp>

//// 定数バッファバインディング
//# include <Siv3D/ConstantBufferBinding.hpp>

// 頂点シェーダ
# include <Siv3D/VertexShader.hpp>

// ピクセルシェーダ
# include <Siv3D/PixelShader.hpp>

// 定数バッファインタフェース
# include <Siv3D/IConstantBuffer.hpp>

// 定数バッファ
# include <Siv3D/ConstantBuffer.hpp>

// 2D シェーダスコープ
# include <Siv3D/ScopedCustomShader2D.hpp>
# include <Siv3D/ScopedConstantBuffer2D.hpp>

//// 3D シェーダスコープ
//# include <Siv3D/ScopedCustomShader3D.hpp>




////////////////////////////////////////////////////////////////
//
//	シーン
//
////////////////////////////////////////////////////////////////

// シーンサイズの決め方
# include <Siv3D/SceneSizeMode.hpp>

// 描画解像度の決め方
# include <Siv3D/SceneResolutionMode.hpp>

// 全画面中のシーンサイズの扱い
# include <Siv3D/FullscreenSceneMode.hpp>

// シーンの表示設定
# include <Siv3D/SceneConfig.hpp>

// MSAA サンプル数
# include <Siv3D/MSAASampleCount.hpp>

// シーン
# include <Siv3D/Scene.hpp>


////////////////////////////////////////////////////////////////
//
//	レンダーステート
//
////////////////////////////////////////////////////////////////

// グラフィックス全般設定
# include <Siv3D/Graphics.hpp>

// 2D グラフィックス設定
# include <Siv3D/Graphics2D.hpp>

// ブレンド係数
# include <Siv3D/BlendFactor.hpp>

// ブレンド操作
# include <Siv3D/BlendOperation.hpp>

// 色書き込みマスク
# include <Siv3D/ColorWriteMask.hpp>

// ブレンドステートの構築
# include <Siv3D/BlendStateBuilder.hpp>

// ブレンドステート
# include <Siv3D/BlendState.hpp>

// 三角形の塗りつぶしモード
# include <Siv3D/TriangleFillMode.hpp>

// カリングモード
# include <Siv3D/CullMode.hpp>

// ラスタライザーステートの構築
# include <Siv3D/RasterizerStateBuilder.hpp>

// ラスタライザーステート
# include <Siv3D/RasterizerState.hpp>

// テクスチャアドレスモード
# include <Siv3D/TextureAddressMode.hpp>

// テクスチャフィルタの手法
# include <Siv3D/TextureFilter.hpp>

// 比較関数
# include <Siv3D/CompareFunction.hpp>

// サンプリング時の境界色
# include <Siv3D/SamplerBorderColor.hpp>

// サンプラーステートの構築
# include <Siv3D/SamplerStateBuilder.hpp>

// サンプラーステート
# include <Siv3D/SamplerState.hpp>

// 深度ステンシルステートの構築
# include <Siv3D/DepthStencilStateBuilder.hpp>

// 深度ステンシルステート
# include <Siv3D/DepthStencilState.hpp>

// 2D 描画の色乗算スコープ
# include <Siv3D/ScopedColorMul2D.hpp>

// 2D 描画の色加算スコープ
# include <Siv3D/ScopedColorAdd2D.hpp>

// 2D 描画のレンダーステートスコープ
# include <Siv3D/ScopedRenderStates2D.hpp>

// 2D 描画のシザー矩形スコープ
# include <Siv3D/ScopedScissorRect2D.hpp>

// 2D 描画のビューポートスコープ
# include <Siv3D/ScopedViewport2D.hpp>
# include <Siv3D/ScopedRenderTarget2D.hpp>
# include <Siv3D/ScopedQuadWarp2D.hpp>

// 2D 描画の座標変換スコープ
# include <Siv3D/Transformer2D.hpp>

////////////////////////////////////////////////////////////////
//
//	2D カメラコントロール
//
////////////////////////////////////////////////////////////////

// 2D カメラの基本クラス
# include <Siv3D/BasicCamera2D.hpp>

// 2D カメラのコントロールの構築
# include <Siv3D/Camera2DControlBuilder.hpp>

// 2D カメラのコントロール
# include <Siv3D/Camera2DControl.hpp>

// 2D カメラ
# include <Siv3D/Camera2D.hpp>






////////////////////////////////////////////////////////////////
//
//	スクリーンキャプチャ
//
////////////////////////////////////////////////////////////////

// スクリーンキャプチャ
# include <Siv3D/ScreenCapture.hpp>


# include <Siv3D/NativeShare.hpp>

////////////////////////////////////////////////////////////////
//
//	フォント
//
////////////////////////////////////////////////////////////////

// グリフインデックス
# include <Siv3D/GlyphIndex.hpp>

// 絵文字
# include <Siv3D/Emoji.hpp>
# include <Siv3D/Icon.hpp>

# include <Siv3D/FontMethod.hpp>
# include <Siv3D/Typeface.hpp>
# include <Siv3D/FontVariationAxis.hpp>
# include <Siv3D/FontFaceProperties.hpp>
# include <Siv3D/GlyphInfo.hpp>
# include <Siv3D/Glyph.hpp>
# include <Siv3D/MSDFGlyph.hpp>
# include <Siv3D/ResolvedGlyph.hpp>
# include <Siv3D/FontOptions.hpp>
# include <Siv3D/Font.hpp>

# include <Siv3D/ReadingDirection.hpp>
# include <Siv3D/OutlineGlyph.hpp>
# include <Siv3D/PolygonGlyph.hpp>
# include <Siv3D/BitmapGlyph.hpp>

# include <Siv3D/TextLayoutResult.hpp>
# include <Siv3D/DrawableText.hpp>
# include <Siv3D/TextStyle.hpp>

# include <Siv3D/GlyphContext.hpp>
# include <Siv3D/ITextEffect.hpp>
# include <Siv3D/TextEffect/NoDraw.hpp>
# include <Siv3D/TextEffect/BasicTextEffect.hpp>
# include <Siv3D/TextEffect/VerticalGradient.hpp>
# include <Siv3D/TextEffect/HorizontalGradient.hpp>
# include <Siv3D/TextEffect/HorizontalGradientHSV.hpp>
# include <Siv3D/TextEffect/QuadWarp.hpp>
# include <Siv3D/TextEffect/FlipX.hpp>
# include <Siv3D/TextEffect/VerticalScale.hpp>
# include <Siv3D/TextEffect/Reflection.hpp>

# include <Siv3D/Theme.hpp>
# include <Siv3D/GUIColorStyle.hpp>
# include <Siv3D/GUIShapeStyle.hpp>
# include <Siv3D/SimpleGUI/SimpleGUILayer.hpp>
# include <Siv3D/SimpleGUI/ISimpleGUIElement.hpp>
# include <Siv3D/SimpleGUI.hpp>
# include <Siv3D/SimpleGUI/SimpleButton.hpp>
# include <Siv3D/SimpleGUI/SimpleCheckBox.hpp>
# include <Siv3D/SimpleGUI/SimpleTooltip.hpp>
# include <Siv3D/SimpleGUI/SimpleDismissibleTooltip.hpp>
# include <Siv3D/SimpleGUI/SimpleProgressBar.hpp>
# include <Siv3D/SimpleGUI/SimpleHueSlider.hpp>


////////////////////////////////////////////////////////////////
//
//	エフェクト
//
////////////////////////////////////////////////////////////////

// エフェクト基本クラス
# include <Siv3D/IEffect.hpp>

// エフェクトのグループ
# include <Siv3D/EffectGroup.hpp>

// 軌跡
# include <Siv3D/Trail.hpp>
# include <Siv3D/TrailMotion.hpp>

// 2D パーティクル
# include <Siv3D/ParticleStyle2D.hpp>
# include <Siv3D/ParticleSystem2D.hpp>


////////////////////////////////////////////////////////////////
//
//	2D 物理演算
//
////////////////////////////////////////////////////////////////

# include <Siv3D/Physics2D.hpp>




# include <Siv3D/StereoSamples.hpp>
# include <Siv3D/StereoSampleInt16.hpp>
# include <Siv3D/StereoSampleFloat32.hpp>
# include <Siv3D/Wave.hpp> // ToDo
# include <Siv3D/WaveProcessing.hpp> // ToDo


# include <Siv3D/AudioFormat.hpp>
# include <Siv3D/IAudioDecoder.hpp>
# include <Siv3D/IAudioEncoder.hpp>
# include <Siv3D/AudioDecoder.hpp> // ToDo
# include <Siv3D/AudioEncoder.hpp> // ToDo

# include <Siv3D/WAVSaveFormat.hpp>
# include <Siv3D/MP3Quality.hpp>
# include <Siv3D/AACQuality.hpp>

# include <Siv3D/AudioFormat/WAVDecoder.hpp>
# include <Siv3D/AudioFormat/WAVEncoder.hpp>
//# include <Siv3D/AudioFormat/AACDecoder.hpp>
# include <Siv3D/AudioFormat/AACEncoder.hpp>
# include <Siv3D/AudioFormat/MP3Decoder.hpp>
# include <Siv3D/AudioFormat/MP3Encoder.hpp>

//# include <Siv3D/AudioFormat/OggVorbisDecoder.hpp>
//# include <Siv3D/AudioFormat/OggVorbisEncoder.hpp>
//# include <Siv3D/AudioFormat/OpusDecoder.hpp>
//# include <Siv3D/AudioFormat/OpusEncoder.hpp>
//# include <Siv3D/AudioFormat/FLACDecoder.hpp>
//# include <Siv3D/AudioFormat/MIDIDecoder.hpp>
//# include <Siv3D/AudioFormat/WMADecoder.hpp>


# include <Siv3D/MicrophoneInfo.hpp>


# include <Siv3D/Print.hpp>
# include <Siv3D/PrintBuffer.hpp>

# include <Siv3D/EngineOption.hpp>



# include <Siv3D/MaterialAlphaMode.hpp>
# include <Siv3D/MaterialTextureSource.hpp>
# include <Siv3D/Material.hpp>
# include <Siv3D/VertexNormalWeighting.hpp>
# include <Siv3D/Vertex3D.hpp>
# include <Siv3D/Box.hpp>
# include <Siv3D/Sphere.hpp>
# include <Siv3D/BoxFace.hpp>
# include <Siv3D/BoxUVMapping.hpp>
# include <Siv3D/Mesh3D.hpp>
# include <Siv3D/Mesh3DPlacement.hpp>
# include <Siv3D/Mesh3DBuilder.hpp>
# include <Siv3D/Mesh3DAssembly.hpp>






# if SIV3D_PLATFORM(WINDOWS)

	// Windows 用の静的リンクライブラリ
	# include <Siv3D/Windows/Libraries.hpp>

# endif

# if (!defined(SIV3D_LIBRARY_BUILD) && !defined(NO_S3D_USING))

	using namespace s3d;
	using namespace std::literals;

# endif
