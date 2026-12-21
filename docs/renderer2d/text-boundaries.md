# 原文の文字境界と日本語の改行候補

[TextBoundary.hpp](../../Siv3D/include/Siv3D/TextBoundary.hpp) はフォント、描画サイズ、エンジンの初期化に依存しない。書記素ごとの選択や文字送りには `Unicode::GraphemeRanges()`、自動改行の候補には `Unicode::LineBreaks()` を使う。どちらも原文の UTF-32 要素を数える。[DrawableText の矩形配置](text-layout.md)も [TextLayout](text-line.md#禁則と省略の境界) で書記素の境界を使って折り返す。合字の途中で分ける場合は行ごとに字形を作り直す。

## 位置の共有

例えば `U"か\u3099👩‍🚀A"` を先頭から 1 書記素ずつ表示する時の停止位置は 0、2、5、6。入力の正規化や、幅 0 の区切り文字の挿入は不要。書記素の範囲 `[begin, end)` と、改行判定の配列の添字 `end` は同じ原文上の位置を表す。

- CRLF の直後は 1 回の強制改行。原文では CR と LF の 2 要素を消費する。末尾が改行なら `Mandatory`、通常の末尾は `EndOfText` なので、最後の空行の有無を区別できる。
- [UAX #29](https://www.unicode.org/reports/tr29/tr29-47.html) の拡張書記素、HarfBuzz のクラスタ、出力グリフには別々の役割がある。例えば欧文の合字 1 つに複数の書記素が対応する。[TextLayout の行組み](text-line.md#段落の折り返しと再配置)では原文上の境界を持ち、字形の配置と対応付ける。
- 幅に合わせて折り返す側は、`Mandatory` を越えずに行末を選ぶ。自動改行が必要な場合は、収まる最後の `Preferred`、なければ最後の `Allowed` を使える。本文・画像の位置・モードが同じなら、幅、色、フォントを変えても候補を再利用できる。

## 絵文字リテラルとグリフの対応

[`_emoji` のコンパイル時検査](../../Siv3D/include/Siv3D/detail/Emoji.ipp)は、同梱フォントで使える表記を誤って拒否しないことを優先する。公開ヘッダに収録表を持たず、未収録の結合列も許容する。[実行時のグリフ判定](../../Siv3D/src/Siv3D/Emoji/CEmoji.cpp)は HarfBuzz で欠字以外の 1 グリフにまとまるかを調べる。未対応の国旗に共通の代替グリフが割り当てられる場合もあるので、この結果だけでは個別の収録を確認できない。

同梱フォントの更新時は、単体のカラーグリフと合字に対応する入力列に、フォントが認める位置で U+FE0F を付けた表記も含めて `_emoji` のコンパイルを確認する。[Unicode の絵文字テストデータ](https://www.unicode.org/Public/17.0.0/emoji/emoji-test.txt)だけでは、私用領域の別表記などが漏れる。[回帰試験](../../Test/Test_Emoji.cpp)には、検査規則を変更する必要があった表記を残す。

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

## BudouX で文節を優先する

[BudouX.hpp](../../Siv3D/include/Siv3D/BudouX.hpp) では、原文上の文節境界と、改行に使える候補とを別々に取得できる。いずれも文字列を変更しない。下の例では「扉を｜開くには｜ボタンを｜長押ししてください。」の 3 か所が `Preferred` になる。行幅が狭くても文節内の `Allowed` で折り返せる。

```cpp
const auto breaks = BudouX::JapaneseLineBreaks(U"扉を開くにはボタンを長押ししてください。", LineBreakMode::JapaneseStrict);
```

- **台詞の送りや強調**には `JapanesePhraseBoundaries()` で入力全体の文節境界を得る。例えば「（これを）」では 1 と 4 が返り、どちらも日本語禁則では折り返せない。選択範囲を決める場合は書記素境界も確認する。
- **自動改行**には `JapaneseLineBreaks()` で禁則を満たす文節境界を優先する。既定は `Japanese`。色や太字の境目で文字列を分けず、画像として挿入した U+FFFC の位置だけを `inlineObjects` に渡す。画像と強制改行の前後では文脈を切り、本文中の通常の U+FFFC はそのまま推定に使う。
- **モデルの有無**は `IsJapaneseModelAvailable()` で調べる。モデルを含めない場合は文節境界が空になり、改行候補は同じモードの `Unicode::LineBreaks()` と一致する。ライブラリのビルドで `SIV3D_DISABLE_BUDOUX` を定義すると、この構成を試せる。

## 実装と計測

[境界判定](../../Siv3D/src/Siv3D/Unicode/SivTextBoundary.cpp)は文字列を直接走査する。結合文字、地域指示記号の偶奇、数値や空白の並びは状態を保持し、引用符などの先読みは結合記号を除く最大 2 単位に限る。日本語の改行判定も同じ走査中に書記素境界を調べる。時間は入力長に比例し、出力以外に入力長に比例する作業配列を持たない。

[Unicode 17.0.0 のデータ](https://www.unicode.org/Public/17.0.0/ucd/)を共通の表にまとめる。UTF-16 の位置変換や、OS ごとのデータの版への依存がない。表の大きさは 256 符号位置ごとのページと索引で 50,176 バイト、属性 109 組を含めて約 50 KiB。プロパティは [生成データ](../../Siv3D/src/Siv3D/Unicode/TextBoundaryData.hpp)だけで引ける。新たな実行時ライブラリの配布は不要になる一方、Unicode 更新時には表と規則の両方を保守する必要がある。

[日本語の文節推定](../../Siv3D/src/Siv3D/Unicode/SivBudouX.cpp)は独立した翻訳単位に [日本語モデル](../../Siv3D/src/Siv3D/Unicode/BudouXModel.hpp)を定数として持つ。キー、重み、索引は合計 18,364 バイト（macOS arm64）。起動時の初期化やファイル読み込みは不要。入力を順に処理し、改行候補に優先度を付ける場合も文節位置の配列を別途作らない。

文節推定に必要な Unicode の一般カテゴリ M は、既存の 8 バイトの属性を保つために 109 バイトの別表にした。参照実装の Python は処理系付属の Unicode データを使うため、版によって新しい結合記号の直前の判定が異なる。例えば U+0897 を「今日は」と「晴れです。」の間に置くと、Unicode 15.0 の Python では位置 3 が文節境界になり、siv8 では結合記号の直前なので除外される。

[境界試験](../../Test/Test_TextBoundary.cpp)のフィルタは `TextBoundary.*`。Unicode の公式データ全件と、日本語の禁則を個別に確認する。[性能測定](../../Test/Test_TextRendering.cpp)には[ホスト別手順](../development/README.md#build-and-test)で Release と `--test-case=TextRendering.boundary_benchmark,TextRendering.budoux_benchmark` を指定する。

Apple M2、macOS arm64、Release で[字形形成の基準測定](text-rendering-baseline.md#長文を一度解決する費用)と同じ会話文を繰り返した。出力配列を再利用し、各処理を独立に計測した。表は各プロセスで予熱後 31 標本を採った中央値の、独立起動 3 回の範囲（µs）。日本語の改行判定は書記素内の分割防止を含む。「文節のみ」は文節の原文位置を得る時間、「Japanese ＋ 文節」は禁則と優先度の判定を合わせた時間。

| UTF-32 要素数 | 書記素範囲 | Unicode | Japanese | JapaneseStrict | 文節のみ | Japanese ＋ 文節 |
|---:|---:|---:|---:|---:|---:|---:|
| 16 | 0.076〜0.081 | 0.069〜0.073 | 0.131〜0.134 | 0.131〜0.134 | 0.103〜0.108 | 0.246〜0.248 |
| 256 | 1.320〜1.323 | 1.612〜1.617 | 2.781〜2.792 | 2.786〜2.794 | 1.591〜1.594 | 4.617〜4.628 |
| 4,096 | 21.0〜21.1 | 26.1〜26.2 | 44.8〜44.9 | 44.8〜46.0 | 25.4〜26.0 | 73.5〜75.5 |
| 65,536 | 336〜342 | 422〜429 | 727〜738 | 724〜740 | 406〜409 | 1,187〜1,198 |

65,536 要素の同じプロセス内で中央値を比較すると、文節の優先による追加時間は 458〜460 µs。字形形成、幅に応じた行末の決定、描画は含まない。文章を固定してウィンドウをリサイズする場合は、表の処理を段落の準備時に 1 回実行すればよい。

## Unicode データの更新

[生成ツール](../../tools/testing/generate_text_boundary_data.py)は Python 3.9 以降の標準ライブラリを使う。[UCD.zip](https://www.unicode.org/Public/17.0.0/ucd/UCD.zip) を作業ツリー外のディレクトリに展開し、リポジトリ直下でそのディレクトリを指定する。Windows でのコマンド名は `python`。

```sh
python3 tools/testing/generate_text_boundary_data.py /tmp/siv8-p2-ucd
python3 tools/testing/generate_text_boundary_data.py --check /tmp/siv8-p2-ucd
```

[右から左に読む文字の連結](text-line.md#右から左に読む文字の連結)には同じ UCD の `extracted/DerivedJoiningType.txt` を使う。書記素・改行判定のレコードは 8 バイトのままにし、連結属性は同じ索引で別に引く。

生成対象は上記の内部ヘッダと [書記素](../../Test/data/unicode/GraphemeBreakTest.txt)・[改行](../../Test/data/unicode/LineBreakTest.txt)の試験入力。個別の解説を除き、全問の符号位置と期待境界を保持する。`--check` は上書きせずに 3 ファイルの一致を調べる。展開先と ZIP は検証後に削除でき、通常のビルドと試験に Python による再生成は不要。

更新時は生成ツールの版と属性名、UAX の規則、公式試験の件数、[依存一覧](../../ThirdParty.md)と[ライセンス表示](../../Siv3D/src/Siv3D/LicenseManager/LicenseList.hpp)を同時に確認する。

## BudouX モデルの更新

macOS と Windows で Python 3.11 以降を使う。参照結果の生成時に配布物内の Python コードを実行するので、[BudouX 0.11.0 の配布元](https://pypi.org/project/budoux/0.11.0/#files)から取得した `budoux-0.11.0.tar.gz` の SHA-256 が `2bae3f7301860ee64471f6505e2f88267343a599089b0740e95812eba76c459a` と一致することを確認してから、作業ツリー外に展開する。パッケージのインストールは不要。

リポジトリ直下で展開先を指定する。Windows では `python` に読み替える。通常のビルドと試験では生成済みのファイルを使う。

```sh
python3 tools/testing/generate_budoux_model.py /tmp/siv8-p3/budoux-0.11.0 --check
python3 tools/testing/generate_budoux_tests.py /tmp/siv8-p3/budoux-0.11.0 --check
```

[モデル変換](../../tools/testing/generate_budoux_model.py)は内部ヘッダを、[参照結果生成](../../tools/testing/generate_budoux_tests.py)は `load_default_japanese_parser().parse_boundaries()` の結果を[試験データ](../../Test/data/budoux/japanese.json)と照合する。差があれば失敗し、`--check` を外すと更新する。検証が済んだらアーカイブと展開先を削除できる。

版を上げる際は両ツールのハッシュとモデルの形式、不可視文字や結合文字の扱い、[同梱ライセンス](../../Siv3D/src/ThirdParty/budoux/LICENSE)、依存一覧とライセンス表示を確認する。[文節と改行の試験](../../Test/Test_BudouX.cpp)は `BudouX.*` で実行する。
