# ゲーム向けの外部書体

[標準書体の見本](../game-fonts.md) からさらに雰囲気を変えたいときの候補です。
ここにある書体は **Siv3D に同梱されません**。画像を開いて作品に合う行を選び、同じ順の表で書体名から配布元の TTF、OFL からその書体のライセンスを確認できます。

[印象の異なる代表例](#印象の異なる代表例) ・ [斜体とスピード感](#斜体とスピード感) ・ [直立とスポーツ](#直立とスポーツ) ・ [丸みと厚み](#丸みと厚み) ・ [縦長と等幅](#縦長と等幅) ・ [SF と装飾](#sf-と装飾)

実際のゲーム画面で選ぶときは、[レースの順位とラップタイム](../game-fonts.md#palm-bay-gp)、[海底探検の得点](../game-fonts.md#海底探検)、[絵本風のタイトル](../game-fonts.md#briar-keep) に描画コードがあります。標準書体だけで作る [音楽ゲームの判定とコンボ](../game-fonts.md#neon-tide) も比較できます。

## 見本の読み方

- Siv3D の MSDF（基本サイズ 64、余白 12）で、英字 46 と 23、数字 44、時刻 29、割合 24、ダメージ 78、回復 68 を描画しました。右側はどの行も同じ輪郭・影・グラデーションです。
- 「数字」は `0123456789` の `getXAdvances(32)` がすべて同じなら「等幅」です。英字や記号は別です。可変幅の数字で時計を作るときは、各桁の位置を固定する方法があります。
- `+ - − : . % , / × ! ?` のうち欠ける記号を表に記しました。`−`（U+2212）と `-`（U+002D）は別の文字です。

## ゲームに追加する

表の書体名を指定すると、選んだ TTF とライセンスだけを取得して検証し、保存先を表示できます。リポジトリのルートで実行します。

```sh
python3 tools/preview/game-fonts/generate.py --fetch-only "Racing Sans One" "Chivo Black Italic"
```

取得元、SHA-256、可変フォントの `style` は [fonts.json](../../../tools/preview/game-fonts/fonts.json) の `name` で引けます。
上の例では、表示された TTF と `OFL.txt` を書体別にアプリの `font/racingsansone/` と `font/chivo/` に置き、[レース結果](../game-fonts.md#palm-bay-gp)に使う [`Font`](../../../Siv3D/include/Siv3D/Font.hpp) をループの外で用意します。可変フォントの Chivo と Big Shoulders はパスの次に [`FontOptions`](../../../Siv3D/include/Siv3D/FontOptions.hpp) を渡します。

```cpp
const Font racing{ FontMethod::MSDF, 64, 12, U"font/racingsansone/RacingSansOne-Regular.ttf" };
const Font chivo{ FontMethod::MSDF, 64, 12, U"font/chivo/Chivo-Italic[wght].ttf",
    FontOptions{ .styleName = U"Black Italic" } };
```

[単独作例](../../README.md#単独作例をビルドして実行)では独自素材がコピーされないので、動作確認には表示された絶対パスも使えます。

フォントをゲームに同梱する場合は、そのファイルの著作権表示とライセンス全文も添えます。
改変して配布する場合は予約フォント名の指定を確認してください。[SIL Open Font License 1.1](https://openfontlicense.org/open-font-license-official-text/)・[FAQ](https://openfontlicense.org/ofl-faq/)

## 印象の異なる代表例

![印象の異なる代表例の英字・数字・時刻・割合・ダメージ・回復の比較](styles.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Exo 2 Black Italic](https://github.com/googlefonts/Exo-2.0/blob/f83ea8a02d3e1d6963ab6e910038521f27e283a2/fonts/ttf/Exo2-BlackItalic.ttf) | 可変幅 | 4 の切り込みと 6・9 の空きが見やすく、+ も太い。連続する 1 は詰まる。 | [OFL](https://github.com/googlefonts/Exo-2.0/blob/f83ea8a02d3e1d6963ab6e910038521f27e283a2/OFL.txt) |
| [Bangers](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bangers/Bangers-Regular.ttf) | 可変幅 | アメコミ調の会心・連撃。文字の高さが踊る。小さな + に注意。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bangers/OFL.txt) |
| [Bungee](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bungee/Bungee-Regular.ttf) | 可変幅 | アーケードのハイスコア。太く丸い角と大きな + が特徴。独特な 4 と 7 は短時間表示で要確認。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bungee/OFL.txt) |
| [Lilita One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lilitaone/LilitaOne-Regular.ttf) | 可変幅 | 丸い 6・9 と穏やかな +。カジュアルな回復やコイン数。1 の幅は狭い。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lilitaone/OFL.txt) |
| [Racing Sans One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/racingsansone/RacingSansOne-Regular.ttf) | 可変幅 | [走行順位やレースの結果](../game-fonts.md#palm-bay-gp)。筆圧の差があり曲線が大きい。小さい + と細い部分に注意。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/racingsansone/OFL.txt) |
| [Orbitron Black](https://github.com/googlefonts/orbitron-vf/blob/f16482824e0ce4d008dee59b9b632e9ce9663359/fonts/ttf/Orbitron-Black.ttf) | 可変幅 | SF のステージ番号。斜線付き 0 が特徴。1 と 0 の幅の差が大きい。 | [OFL](https://github.com/googlefonts/orbitron-vf/blob/f16482824e0ce4d008dee59b9b632e9ce9663359/OFL.txt) |

## 斜体とスピード感

![斜体とスピード感の英字・数字・時刻・割合・ダメージ・回復の比較](italic.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Rubik Black Italic](https://github.com/googlefonts/rubik/blob/9167c98fa8699d75ee51769eba20d81beb16bcb5/fonts/ttf/Rubik-BlackItalic.ttf) | 可変幅 | 丸く太い斜体。6 や 9 が大きく、広い枠に向く。 | [OFL](https://github.com/googlefonts/rubik/blob/9167c98fa8699d75ee51769eba20d81beb16bcb5/OFL.txt) |
| [Chivo Black Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chivo/Chivo-Italic%5Bwght%5D.ttf) | 等幅 | [ラップタイム](../game-fonts.md#palm-bay-gp)に使える斜体。1 の足と丸い 6。スタイル名は `Black Italic`。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chivo/OFL.txt) |
| [Saira Black Italic](https://github.com/googlefonts/Saira/blob/1916f2a575479b626238d9842126e63aa208eebf/Saira/fonts/ttf/Saira-BlackItalic.ttf) | 可変幅 | スピード感のあるコンボ。開いた 4 と直線的な +。1 で幅が縮む。 | [OFL](https://github.com/googlefonts/Saira/blob/1916f2a575479b626238d9842126e63aa208eebf/OFL.txt) |
| [Kanit Black Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/Kanit-BlackItalic.ttf) | 可変幅 | 強く前傾したフィニッシュ表示。字間が密で 4 の穴が小さい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/OFL.txt) |
| [Kanit ExtraBold Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/Kanit-ExtraBoldItalic.ttf) | 可変幅 | レースの順位に。Black Italic より 4 と 9 の空きに余裕がある。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/OFL.txt) |
| [Tomorrow Black Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/tomorrow/Tomorrow-BlackItalic.ttf) | 可変幅 | 太く横長のレーシング演出。1 文字が大きく末尾の余白が要る。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/tomorrow/OFL.txt) |
| [Chakra Petch Bold Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chakrapetch/ChakraPetch-BoldItalic.ttf) | 可変幅 | スポーツ系のラップ結果。斜体でも 6 と 9 の内側が広く軽快。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chakrapetch/OFL.txt) |
| [Quantico Bold Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/quantico/Quantico-BoldItalic.ttf) | 可変幅 | 角を削った斜体。薄めのレーシング表示や軍用パネルに。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/quantico/OFL.txt) |
| [Fugaz One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/fugazone/FugazOne-Regular.ttf) | 可変幅 | 大きなスポーツ系ボーナス。丸みが強い斜体。 `−` なし。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/fugazone/OFL.txt) |
| [Barlow Condensed Black Italic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/barlowcondensed/BarlowCondensed-BlackItalic.ttf) | 可変幅 | 狭い場所の連撃。斜めの縦長。6 や 9 の穴は縮小で閉じやすい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/barlowcondensed/OFL.txt) |

## 直立とスポーツ

![直立とスポーツの英字・数字・時刻・割合・ダメージ・回復の比較](upright.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Changa One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/changaone/ChangaOne-Regular.ttf) | 等幅 | コミカルな結果画面。標準の Changa One Italic と同じ太さの直立体。小さい 8 は詰まりやすい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/changaone/OFL.txt) |
| [Archivo Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/archivoblack/ArchivoBlack-Regular.ttf) | 等幅 | 丸い 3 と大きな +。読みやすさを重視するカウンターに。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/archivoblack/OFL.txt) |
| [Exo 2 Black](https://github.com/googlefonts/Exo-2.0/blob/f83ea8a02d3e1d6963ab6e910038521f27e283a2/fonts/ttf/Exo2-Black.ttf) | 可変幅 | 角を丸めた直立の太字。普通のスコア表示に。1 が細い。 | [OFL](https://github.com/googlefonts/Exo-2.0/blob/f83ea8a02d3e1d6963ab6e910038521f27e283a2/OFL.txt) |
| [Saira Black](https://github.com/googlefonts/Saira/blob/1916f2a575479b626238d9842126e63aa208eebf/Saira/fonts/ttf/Saira-Black.ttf) | 可変幅 | 角を丸めた太い見出し。7 から 6 への流れが軽快。 | [OFL](https://github.com/googlefonts/Saira/blob/1916f2a575479b626238d9842126e63aa208eebf/OFL.txt) |
| [Kanit Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/Kanit-Black.ttf) | 可変幅 | 黒々した平たい得点表示。穴が小さく、強い縁で詰まりやすい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kanit/OFL.txt) |
| [Russo One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/russoone/RussoOne-Regular.ttf) | 可変幅 | 機械的な直線と丸い角を組み合わせたステージ番号に。 `−` なし。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/russoone/OFL.txt) |
| [Oxanium Bold](https://github.com/googlefonts/oxanium/blob/a8f39e0c71186190027a093e9001459410192d1e/fonts/ttf/Oxanium-Bold.ttf) | 等幅 | 時計や小さな計器。標準の ExtraBold より線が細く内側に余白が残る。 | [OFL](https://github.com/googlefonts/oxanium/blob/a8f39e0c71186190027a093e9001459410192d1e/OFL.txt) |
| [Chakra Petch Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chakrapetch/ChakraPetch-Bold.ttf) | 可変幅 | 角を落とした計器風。8 の内側は広いが、1 の細さで時計の幅が変わる。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/chakrapetch/OFL.txt) |
| [Rajdhani Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rajdhani/Rajdhani-Bold.ttf) | 可変幅 | 縦長の計器。細めで内側の抜けが大きい。1 が狭い。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rajdhani/OFL.txt) |
| [Barlow Semi Condensed Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/barlowsemicondensed/BarlowSemiCondensed-Black.ttf) | 可変幅 | 縦長のリザルト。数字の縦棒が強く、桁が増えても横に広がりにくい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/barlowsemicondensed/OFL.txt) |

## 丸みと厚み

![丸みと厚みの英字・数字・時刻・割合・ダメージ・回復の比較](round.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Bowlby One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bowlbyone/BowlbyOne-Regular.ttf) | 可変幅 | 横幅のあるボーナス表示。太い縁を付けると数字どうしがつながる。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bowlbyone/OFL.txt) |
| [Titan One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/titanone/TitanOne-Regular.ttf) | 可変幅 | ぷっくりした丸い縁と数字。お菓子や玩具の演出。8 の穴が小さい。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/titanone/OFL.txt) |
| [Passion One Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/passionone/PassionOne-Bold.ttf) | 可変幅 | Black より 6 と 9 の内側が開く。太さを残して狭い枠に収めたいときに。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/passionone/OFL.txt) |
| [Passion One Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/passionone/PassionOne-Black.ttf) | 可変幅 | 極太の獲得量。6 と 9 の穴がほぼ線状。短い大見出し向け。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/passionone/OFL.txt) |
| [Wendy One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wendyone/WendyOne-Regular.ttf) | 可変幅 | 文字ごとに傾きが違うユーモラスな字形。9 の尻尾に動きがある。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wendyone/OFL.txt) |
| [Londrina Solid Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/londrinasolid/LondrinaSolid-Black.ttf) | 可変幅 | 手描き看板のような太さ。輪郭がゆらぐ大きな見出しに。 `−` なし。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/londrinasolid/OFL.txt) |
| [Rowdies Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rowdies/Rowdies-Bold.ttf) | 可変幅 | 少しゆがんだ 4 と丸い 6。玩具のような報酬表示。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rowdies/OFL.txt) |
| [Paytone One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/paytoneone/PaytoneOne-Regular.ttf) | 可変幅 | カジュアルな実績表示。丸い 3 と三角の穴がある 4。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/paytoneone/OFL.txt) |
| [Bakbak One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bakbakone/BakbakOne-Regular.ttf) | 可変幅 | 角の丸い短いスコア。太さと空白のバランスがよいが 1 が細い。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bakbakone/OFL.txt) |
| [Unbounded Black](https://github.com/googlefonts/unbounded/blob/f3ec43228a864a72487e41552e2140efab9884ea/fonts/ttf/Unbounded-Black.ttf) | 可変幅 | 横幅を使う大きなボーナス。円形の 6 と 9 が強い。長いスコアには広すぎる。 | [OFL](https://github.com/googlefonts/unbounded/blob/f3ec43228a864a72487e41552e2140efab9884ea/OFL.txt) |

## 縦長と等幅

![縦長と等幅の英字・数字・時刻・割合・ダメージ・回復の比較](narrow.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Anton](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/anton/Anton-Regular.ttf) | 可変幅 | 背の高いポスターや順位。縦線が強く、1 が細いのでタイマーでは幅が変わる。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/anton/OFL.txt) |
| [Big Shoulders Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bigshoulders/BigShoulders%5Bopsz,wght%5D.ttf) | 可変幅 | 縦長のポスターや順位に。1 がとても細い。スタイル名は `Black`。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/bigshoulders/OFL.txt) |
| [Saira Condensed Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/sairacondensed/SairaCondensed-Black.ttf) | 可変幅 | 縦長の強調数字。狭いコンボ枠に。0・6 の穴を小サイズで確認。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/sairacondensed/OFL.txt) |
| [Teko Bold](https://github.com/googlefonts/teko/blob/6715caf853f342eef57ea367b6c2991cd3928398/fonts/ttf/Teko-Bold.ttf) | 可変幅 | 縦長で角張った残弾数。小さな + は縁の中に沈みやすい。 | [OFL](https://github.com/googlefonts/teko/blob/6715caf853f342eef57ea367b6c2991cd3928398/OFL.txt) |
| [Squada One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/squadaone/SquadaOne-Regular.ttf) | 可変幅 | 幅の狭いステータス表示。細い 1 と角張った 3。 `−` なし。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/squadaone/OFL.txt) |
| [Staatliches](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/staatliches/Staatliches-Regular.ttf) | 可変幅 | 細長いポスターやカウントダウン。1 の幅が特に狭い。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/staatliches/OFL.txt) |
| [Iceberg](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/iceberg/Iceberg-Regular.ttf) | 等幅 | 細い角形の等幅数字。氷や機器の演出。太縁を主役にすると細い縦線が負ける。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/iceberg/OFL.txt) |
| [Iceland](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/iceland/Iceland-Regular.ttf) | 等幅 | 小ぶりなデジタル時計。数字幅は一定。軽く見せたいときに。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/iceland/OFL.txt) |
| [Jersey 10](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/jersey10/Jersey10-Regular.ttf) | 可変幅 | [ドット絵の得点と深度](../game-fonts.md#海底探検)。段の付いた 4 と 6 を原寸で確認。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/jersey10/OFL.txt) |
| [Rubik Mono One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rubikmonoone/RubikMonoOne-Regular.ttf) | 等幅 | 広い等幅。単発の獲得量で重量感が出る。長い時計や説明には幅を取りすぎる。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rubikmonoone/OFL.txt) |

## SF と装飾

![SF と装飾の英字・数字・時刻・割合・ダメージ・回復の比較](sci-fi.png)

| 書体（配布元） | 数字 | 見どころ | ライセンス |
|---|---|---|---|
| [Audiowide](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/audiowide/Audiowide-Regular.ttf) | 可変幅 | SF の速度計に。横長の 0 に斜線が入る。1 と 0 の幅に大差がある。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/audiowide/OFL.txt) |
| [Bruno Ace](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/brunoace/BrunoAce-Regular.ttf) | 可変幅 | 未来的な細いライン。広いパネルが必要。0 と 1 の幅が大きく違う。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/brunoace/OFL.txt) |
| [Goldman Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/goldman/Goldman-Bold.ttf) | 可変幅 | 横長のメカ表示。大きな 3 と扁平な 6。広めの余白が必要。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/goldman/OFL.txt) |
| [Tektur Black](https://github.com/googlefonts/Tektur/blob/0313e9612ed814c7a480fa54c7b295452b966954/fonts/ttf/Tektur-Black.ttf) | 可変幅 | 多角形のブロック。大きなステージ見出し向け。4 が H に近く見える。 | [OFL](https://github.com/googlefonts/Tektur/blob/0313e9612ed814c7a480fa54c7b295452b966954/OFL.txt) |
| [Tomorrow ExtraBold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/tomorrow/Tomorrow-ExtraBold.ttf) | 可変幅 | 角を切った重い直立体。巨大な得点やボスのカウント向け。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/tomorrow/OFL.txt) |
| [Zen Dots](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zendots/ZenDots-Regular.ttf) | 可変幅 | 横長のネオン看板風。0 の大きさが際立ち、連続する数字の幅が大きく変わる。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zendots/OFL.txt) |
| [Wallpoet](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wallpoet/Wallpoet-Regular.ttf) | 可変幅 | 分割線のある電子表示。数字の読み取りには十分なサイズが要る。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wallpoet/OFL.txt) |
| [Black Ops One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/blackopsone/BlackOpsOne-Regular.ttf) | 可変幅 | ミリタリー調の残弾や大きなカウント。ステンシルの切れ目は小サイズに不向き。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/blackopsone/OFL.txt) |
| [Keania One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/keaniaone/KeaniaOne-Regular.ttf) | 可変幅 | ステンシル風の見出し。切れ目が残る大きさで使う。7 と + の見分けに注意。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/keaniaone/OFL.txt) |
| [Ruslan Display](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/ruslandisplay/RuslanDisplay-Regular.ttf) | 可変幅 | 装飾の多い紋章風。[絵本の表紙](../game-fonts.md#briar-keep)のように大きく組む題字に。 | [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/ruslandisplay/OFL.txt) |
