# ゲームの書体見本を再生成する

[英数字の標準書体](../../../app-dev/guides/game-fonts.md)・[外部書体](../../../app-dev/guides/game-fonts/catalog.md) と [日本語の書体](../../../app-dev/guides/japanese-game-fonts.md) を、現在のチェックアウトの Siv3D で描き直します。
英数字はそのまま、日本語は各コマンドに `--japanese` を加えて [漢字と縦書きの検証表](../../../app-dev/guides/japanese-game-fonts/coverage.md) も生成します。
標準書体は `Typeface` を使います。外部書体は検証用のキャッシュから読み込み、ゲームやリポジトリには同梱しません。

## 描画結果を確認する

リポジトリのルートで実行します。Python 3.9 以降、初回取得に `curl`、描画には [単独作例の実行環境](../../../app-dev/README.md#単独作例をビルドして実行) とウィンドウを開ける環境が必要です。
Apple Silicon の macOS では Xcode と Metal Toolchain を用意してサンドボックス外で実行します。Windows x64 では Visual Studio の x64 開発者シェルで `python3` を `python` に読み替えます。

```sh
python3 tools/preview/game-fonts/generate.py --check
```

初回は外部素材を取得・検証します。[generate.py](generate.py) は [app-dev/run.py](../../../app-dev/run.py) に [Main.cpp](Main.cpp) または [Japanese.cpp](Japanese.cpp) を渡し、エンジンの差分ビルドを行います。
標準書体の `bundled.png` を先頭に、1 フレームにつき 1 枚をキャプチャします。
[ガイド用の保存処理](Capture.hpp)は再生成時間と容量のバランスを取って PNG の圧縮レベルを 6 に固定します。
単色の背景に文字が並ぶ見本は行フィルタを使わず、ゲーム画面では行フィルタを使う場合も試して小さい方を採用します。通常の `run.py --capture` の設定は変わりません。

- `--check` は掲載中のファイルとバイト単位で一致すれば終了コード 0 です。差があればファイル名を表示し、生成物を一時フォルダに残して終了コード 1 を返します。ガイドは変更しません。
- 出力オプションを省くと常に一時フォルダに生成します。`--output PATH` では指定したフォルダの同名ファイルを上書きします。出力先は `Results` に表示されます。
- 描画環境や PNG エンコーダーの違いでも差が出ます。変更のあった行を原寸で開き、数字の内側、時刻の区切り、回復量の `+`、輪郭と影の欠けを確認します。

意図した差分を確認できたら、同じ素材を使ってガイドを更新します。

```sh
python3 tools/preview/game-fonts/generate.py --offline --update
```

すべての描画と寸法の検査が成功した後、[英数字](../../../app-dev/guides/game-fonts/) または [日本語](../../../app-dev/guides/japanese-game-fonts/) のフォルダで差分のあるファイルだけを書き込みます。

## 英数字の作例

次のコマンドで、標準書体と [fonts.json](fonts.json) の比較画像に続いて[各書体を使ったゲーム画面](../../../app-dev/guides/game-fonts.md#書体を主役にした作例)を撮影します。出力先は一時フォルダです。

```sh
python3 tools/preview/game-fonts/generate.py
```

| 画面と描画関数 | 書体の指定と確認箇所 |
|---|---|
| [音楽ゲーム](Rhythm.hpp)　`DrawRhythm(hit, hud)` | 標準の Changa One Italic と Oxanium ExtraBold。キーの大文字の高さと数字の位置。外部素材なしで[この場面だけ実行](../../../app-dev/guides/game-fonts.md#作例を実行する)できます。 |
| [レース結果](Rally.hpp)　`DrawRally(racing, chivo)` | Racing Sans One と Chivo の `Black Italic`。各ラップの幅が `00:00.000` と等しく 230 px に収まるかを検査します。 |
| [海底探検](Dive.hpp)　`DrawDive(pixel)` | Jersey 10。得点の字形の段差とスプライトの 4 px 角のドットを原寸で比べます。 |
| [絵本の表紙](Storybook.hpp)　`DrawStorybook(display, menu)` | Ruslan Display と標準の M+ 1p Bold。題字の切り込みと、金色の文字からのぞく銅色の下地。 |

[Main.cpp](Main.cpp) の `LoadSheets()` で用意したフォントを `DrawExample()` で各画面に渡します。作例を追加するには [generate.py](generate.py) の `render()` で `scenes` に出力名と高さを加え、`DrawExample()` に同名の分岐を追加します。幅は 1,440 px です。

## 日本語の見本と検証表

```sh
python3 tools/preview/game-fonts/generate.py --japanese --check
python3 tools/preview/game-fonts/generate.py --japanese --offline --update
```

[Japanese.cpp](Japanese.cpp) は標準書体と [japanese.json](japanese.json) の各組を描いた後、[generate.py](generate.py) の `render_japanese()` にある `scenes` の順に作例を撮影します。書体の読み込みや検証に失敗したら `run.log` と素材の版を確認してください。

| 作例 | 見るところ |
|---|---|
| [喫茶店](Cafe.hpp)・[戦闘](Combat.hpp) | 共通の背景と台詞、縦の技名、影と縁を付けた勝利表示 |
| [発車案内](Departures.hpp)・[章扉](Whale.hpp) | 行先と矢印の間隔、縦の章題と台詞を置く余白 |
| [黒板](Chalkboard.hpp)・[パン屋](Bakery.hpp) | 字と下線をまとめて傾ける方法、太さと縁取りで目立たせる商品名 |
| [メッセージ](Messages.hpp) | 新着の台詞と選択中の操作をそれぞれサイズと太さで区別する方法 |

- **漢字**　Python の `euc_jp` で JIS X 0208 の 16〜47 区と 48〜84 区を Unicode に変換します。未割当の区点を除き、重複なしでそれぞれ 2,965 字と 3,390 字になることを確かめます。Siv3D の `Font::hasGlyph(char32)` で主書体の収録を数えます。別に難字・人名・全角記号を調べます。異体字シーケンスや字形の地域差は数えません。
- **縦書き**　`properties().hasVertical` と、単字の横・縦で `getGlyphIndex` が等しい文字を記録します。縦の「…」は `generateOutlineGlyph` で取得した輪郭の幅と高さを比べます。会話・章番号・操作表示は代替を切った `getResolvedGlyphs` で両方向の欠字を調べます。会話は矩形内で全文が収まることも確認します。原寸で右欄の「……」の向きや、長音、小書き、句読点の位置と改列を見ます。
- **比較例**　喫茶店は固定シードで背景を共通にします。戦闘の画像では「霆」の字形と、勝利表示の縁や影が枠に収まるかを原寸で目視します。欠字の図では「霙」だけが代替になることを調べ、先頭の送り幅を着色します。発車案内は行先が矢印の手前に収まるかを検査します。
- **更新**　実行先に一時保存した `coverage.json` から配布元と測定結果を合わせた `coverage.md` を生成します。ファイルの版や見本の行を変えた場合は、[選び方](../../../app-dev/guides/japanese-game-fonts.md)の所見も原寸で照合します。組の追加時は `coverage_table()` の見出しも確認します。
- **作例の追加**　`scenes` に出力名と高さを加え、`Japanese.cpp` の `DrawExample()` で同じ名前の場面を描きます。幅は 1,440 px です。複数の太さを使い分けられるよう、`cast.at()` には `japanese.json` のウェイトを含む `name` を指定します。

## 外部素材の取得と検証

ゲームで使う書体だけを取得するには、[英数字のカタログ](../../../app-dev/guides/game-fonts/catalog.md) または [日本語の検証表](../../../app-dev/guides/japanese-game-fonts/coverage.md) の書体名をウェイトまで指定します。日本語には `--japanese` を付けます。

```sh
python3 tools/preview/game-fonts/generate.py --fetch-only "Jersey 10"
python3 tools/preview/game-fonts/generate.py --japanese --fetch-only "LINE Seed JP Regular" "LINE Seed JP Bold"
```

`--fetch-only` はビルドせずに TTF と `OFL.txt` を取得・検証します。書体名を指定すると、各ファイルの保存先も表示します。複数のウェイトで同じライセンスを共有します。名前が一つでも見つからなければ取得前に停止します。

書体名を省くと、選んだカタログの全件が対象になります。全画面をオフラインで再生成する場合は、あらかじめ全件を取得します。

```sh
python3 tools/preview/game-fonts/generate.py --fetch-only
python3 tools/preview/game-fonts/generate.py --offline --check
```

- [fonts.json](fonts.json) と [japanese.json](japanese.json) に配布元のコミットを固定した URL と SHA-256 を記録しています。
- 取得済みのファイルも毎回検証します。`--offline` は不足があれば停止します。ハッシュが一致しない場合は表示されたファイルを確認し、新しい `--cache-dir PATH` で取得し直せます。
- キャッシュの既定値はシステムの一時フォルダ内の `siv8-game-fonts/` です。別の場所に残す場合は取得と描画の両方で同じ `--cache-dir PATH` を指定します。
- 確認後は不要な出力先と素材キャッシュを削除できます。描画用の一時フォルダは成功時に自動削除します。失敗時は `Output` に表示されたフォルダの `build.log` と `run.log` を確認できます。

## 書体を入れ替える

英数字の標準書体は `Main.cpp` の `LoadSheets()`、外部書体は `fonts.json` のシート名と配列順で見本が決まります。
標準書体を同じファイル名で更新すると、[エンジン](../../../Siv3D/src/Siv3D/EngineResource/CEngineResource.cpp) は展開済みの旧版を優先します。
`--cache-dir` が指定するのは外部書体の保存先です。標準書体の差し替え時は、旧版が展開されていない環境で新しい字形を確認してください。

外部書体を変更したら TTF とライセンスの原本を照合し、保存前のバイト列の SHA-256、配布元、書体名、必要に応じて可変フォントの `style` を更新します。
カタログの表も同じ行順で配布元・ライセンス・数字の送り幅・記号を確認します。行数や描画寸法を変える場合は `generate.py` の寸法検査も確認してください。

日本語の検証では、TTF の拡張子を除いたファイル名と Siv3D が読み込んだ PostScript 名を照合します。異なる場合は [japanese.json](japanese.json) の `postscript` に実際の内部名を指定します。
例えば M PLUS Rounded 1c は `MPLUSRounded1c-Bold.ttf` に対して `RoundedMplus1c-Bold` です。掲載版の Google Fonts では TTF は `ofl/mplusrounded1c/`、著作権表示の一致する `OFL.txt` は旧名の `ofl/roundedmplus1c/` にあります。
