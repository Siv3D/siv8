# 原文の文字境界と日本語の改行候補

[TextBoundary.hpp](../../Siv3D/include/Siv3D/TextBoundary.hpp) はフォント、描画サイズ、エンジンの初期化に依存しない。書記素ごとの選択や文字送りには `Unicode::GraphemeRanges()`、自動改行の候補には `Unicode::LineBreaks()` を使う。どちらも原文の UTF-32 要素を数える。既存の `StringView::layout()` や [DrawableText の矩形配置](text-layout.md)の動作は変わらない。

## 位置の共有

例えば `U"か\u3099👩‍🚀A"` を先頭から 1 書記素ずつ表示する時の停止位置は 0、2、5、6。入力の正規化や、幅 0 の区切り文字の挿入は不要。書記素の範囲 `[begin, end)` と、改行判定の配列の添字 `end` は同じ原文上の位置を表す。

- CRLF の直後は 1 回の強制改行。原文では CR と LF の 2 要素を消費する。末尾が改行なら `Mandatory`、通常の末尾は `EndOfText` なので、最後の空行の有無を区別できる。
- [UAX #29](https://www.unicode.org/reports/tr29/tr29-47.html) の拡張書記素、HarfBuzz のクラスタ、出力グリフには別々の役割がある。例えば欧文の合字 1 つに複数の書記素が対応する。[再設計案](proposals/text-rendering.md)では原文上の境界を持ち、字形の配置と対応付ける。
- 幅に合わせて折り返す側は、`Mandatory` を越えずに `Allowed` から行末を選ぶ。文節境界を優先する場合も、禁則で除外した位置を候補に戻さない。幅、色、フォントを変えても、本文とモードが同じなら境界の解析結果を再利用できる。

## 日本語向けの調整

[UAX #14](https://www.unicode.org/reports/tr14/tr14-55.html) の既定規則を `LineBreakMode::Unicode` で使う。言語別辞書を使わず、複雑な文脈を必要とする SA は LB1 に従って分類する。改行規則と書記素境界は独立しており、例えば © と絵文字修飾子の間には規格上の改行候補がある。

日本語の 2 モードは [日本語組版処理の要件](https://www.w3.org/TR/jlreq/) の行頭・行末禁則と分割禁止を参考に、次の範囲で調整する。約物間の空き量、行長調整、ぶら下げの処理は含まない。

| 規則 | 適用内容 |
|---|---|
| 共通 | 書記素の途中では改行しない。明示改行を優先する。 |
| 括弧・句読点 | 開き括弧の直後や、それに続く空白の後では折り返さない。閉じ括弧や句読点、感嘆符、中点、繰り返し記号など（CL・CP・EX・NS・IN と QU の終わり引用符）は空白の後でも行頭に置かない。 |
| 連続記号 | U+2015 を B2 に含め、ダッシュの連続を分割しない。三点リーダーは IN、くの字点 U+3031〜U+3034 は NS として扱う。 |
| `Japanese` | 小書きの仮名や長音符（CJ）を ID として扱い、例えば「きゃ」「コー」の途中を候補にできる。 |
| `JapaneseStrict` | 上記から CJ の直前だけを除く。CJ 自体を NS に変えると、「コー％」で「％」の前が改行可能になってしまう。 |

例えば「コーヒー」の候補を `｜` で示すと、`Japanese` は `「コ｜ー｜ヒ｜ー」`、`JapaneseStrict` は `「コー｜ヒー」` になる。どちらも開き括弧の直後と閉じ括弧の直前では折り返さない。

## 実装と計測

[境界判定](../../Siv3D/src/Siv3D/Unicode/SivTextBoundary.cpp)は文字列を直接走査する。結合文字、地域指示記号の偶奇、数値や空白の並びは状態を保持し、引用符などの先読みは結合記号を除く最大 2 単位に限る。日本語の改行判定も同じ走査中に書記素境界を調べる。時間は入力長に比例し、出力以外に入力長に比例する作業配列を持たない。

[Unicode 17.0.0 のデータ](https://www.unicode.org/Public/17.0.0/ucd/)を共通の表にまとめる。UTF-16 の位置変換や、OS ごとのデータの版への依存がない。表の大きさは 256 符号位置ごとのページと索引で 50,176 バイト、属性 95 組を含めて約 50 KiB。プロパティは [生成データ](../../Siv3D/src/Siv3D/Unicode/TextBoundaryData.hpp)だけで引ける。新たな実行時ライブラリの配布は不要になる一方、Unicode 更新時には表と規則の両方を保守する必要がある。

[境界試験](../../Test/Test_TextBoundary.cpp)のフィルタは `TextBoundary.*`。Unicode の公式データ全件と、日本語の禁則を個別に確認する。[性能測定](../../Test/Test_TextRendering.cpp)のフィルタは `TextRendering.boundary_benchmark`。[ホスト別手順](../development/README.md#build-and-test)で Release を指定する。

Apple M2、macOS arm64、Release で[字形形成の基準測定](text-rendering-baseline.md#長文を一度解決する費用)と同じ会話文を繰り返した。出力配列を再利用し、各処理を独立に計測した。表は各プロセスで予熱後 31 標本を採った中央値の、独立起動 3 回の範囲（µs）。日本語の改行判定は書記素内の分割防止を含む。

| UTF-32 要素数 | 書記素範囲 | Unicode | Japanese | JapaneseStrict |
|---:|---:|---:|---:|---:|
| 16 | 0.078〜0.083 | 0.069〜0.073 | 0.133〜0.143 | 0.133〜0.142 |
| 256 | 1.33〜1.41 | 1.62〜1.73 | 2.81〜2.98 | 2.81〜2.99 |
| 4,096 | 21.1〜59.5 | 26.0〜27.7 | 45.1〜48.0 | 45.2〜62.0 |
| 65,536 | 340〜345 | 421〜436 | 729〜746 | 728〜730 |

## Unicode データの更新

[生成ツール](../../tools/testing/generate_text_boundary_data.py)は Python 3.9 以降の標準ライブラリを使う。[UCD.zip](https://www.unicode.org/Public/17.0.0/ucd/UCD.zip) を作業ツリー外のディレクトリに展開し、リポジトリ直下でそのディレクトリを指定する。Windows でのコマンド名は `python`。

```sh
python3 tools/testing/generate_text_boundary_data.py /tmp/siv8-p2-ucd
python3 tools/testing/generate_text_boundary_data.py --check /tmp/siv8-p2-ucd
```

生成対象は上記の内部ヘッダと [書記素](../../Test/data/unicode/GraphemeBreakTest.txt)・[改行](../../Test/data/unicode/LineBreakTest.txt)の試験入力。個別の解説を除き、全問の符号位置と期待境界を保持する。`--check` は上書きせずに 3 ファイルの一致を調べる。展開先と ZIP は検証後に削除でき、通常のビルドと試験に Python による再生成は不要。

更新時は生成ツールの版と属性名、UAX の規則、公式試験の件数、[依存一覧](../../ThirdParty.md)と[ライセンス表示](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp)を同時に確認する。
