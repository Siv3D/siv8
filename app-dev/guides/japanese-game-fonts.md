# ゲームの日本語書体を選ぶ

**「雨がやむまで、ここにいて。」** を誰の声で読ませたいでしょうか。
同じ背景で縦の題字と台詞だけを替えました。選択肢はどの画面も標準の M+ 1p Medium です。

![夜の喫茶店。左上はしっぽり明朝、右上はクレー、左下は Zen Maru Gothic、右下は DotGothic16](japanese-game-fonts/cafe.png)

| 目指す場面 | 最初に試す書体 | 組み合わせ方 |
|---|---|---|
| 誰もいないはずの店で声がする | 左上の [しっぽり明朝](#物語と明朝) | 縦の章題と地の文をそろえる。手紙を見つけたときだけ硬筆に替え、書き手の存在を感じさせる。 |
| 引き出しに残っていた友人のメモ | 右上の [クレー One](#手紙と日記) | 紙面には手書きの線を残す。記録画面では本文用の書体に戻すと、小さな字でも読み返しやすい。 |
| 雨宿りの動物が一匹ずつ増える店 | 左下の [Zen Maru Gothic](#丸みと遊び) | 吹き出しと品名の丸みをそろえる。品名・価格・売り切れ表示を太さで区別するなら [M PLUS Rounded 1c](#m-plus-rounded-1c) も試す。 |
| 電源の切れていた端末から届く通信 | 右下の [DotGothic16](#端末と看板) | 端末の中の文字に限って使う。人物の声と機械からの通信を、色を変えずに区別できる。 |

作品の指定があればそれを優先します。まず一番印象に残したい言葉を決め、**題字・長く読む文・小さな操作表示**のどこまで同じ書体を使うか選びます。
候補を二つに絞ったら、[原寸の場面](japanese-game-fonts/cafe.png)と実際のゲームの最小表示で比べます。
外部素材を追加できない場合は[標準書体](#標準書体)から選べます。

[作例と描画コード](#書体を主役にした作例) ・ [同じ原稿で比べる](#同じ原稿で比べる) ・ [縦書きの違い](#縦書きで差が出る文字) ・ [漢字と代替書体](#題字の一字が欠けたら) ・ [全書体の検証表と入手先](japanese-game-fonts/coverage.md) ・ [ゲームへの追加](#ゲームへの追加) ・ [英数字の見本](game-fonts.md)

## 書体を主役にした作例

| 場面と選び方 | 主な書体 | 原寸見本 | 描画コード |
|---|---|---|---|
| [台詞で雰囲気を変える](#ゲームの日本語書体を選ぶ) | Shippori Mincho SemiBold、Klee One SemiBold、Zen Maru Gothic Bold、DotGothic16 | [喫茶店](japanese-game-fonts/cafe.png) | [DrawStory](../../tools/preview/game-fonts/Japanese.cpp)・[DrawCafe](../../tools/preview/game-fonts/Cafe.hpp) |
| [縦書きの章扉](#鯨の渡る夜) | Zen Old Mincho Medium | [章扉](japanese-game-fonts/whale.png) | [DrawWhale](../../tools/preview/game-fonts/Whale.hpp) |
| [教室に残された手がかり](#流れ星の観測会) | Yusei Magic | [黒板](japanese-game-fonts/chalkboard.png) | [DrawChalkboard](../../tools/preview/game-fonts/Chalkboard.hpp) |
| [新商品と売り値](#ふたごのくまパン) | M PLUS Rounded 1c の Medium、Bold、ExtraBold | [パン屋](japanese-game-fonts/bakery.png) | [DrawBakery](../../tools/preview/game-fonts/Bakery.hpp) |
| [スマホの会話と選択肢](#夜凪交差点) | LINE Seed JP の Regular、Bold | [交差点](japanese-game-fonts/messages.png) | [DrawMessages](../../tools/preview/game-fonts/Messages.hpp) |
| [技名と勝利表示](#一瞬で読ませる技名と勝利表示) | Yuji Syuku、Dela Gothic One、Reggae One | [戦闘](japanese-game-fonts/combat.png) | [DrawCombat](../../tools/preview/game-fonts/Combat.hpp) |
| [長い行先と時刻](#wdxl-lubrifont-jp-n) | WDXL Lubrifont JP N | [発車案内](japanese-game-fonts/departures.png) | [DrawDepartures](../../tools/preview/game-fonts/Departures.hpp) |
| [難字を含む題字](#題字の一字が欠けたら) | M+ 1p Black、Noto Sans CJK JP Medium（標準） | [欠字と代替](japanese-game-fonts/fallback.png) | [DrawFallback](../../tools/preview/game-fonts/Japanese.cpp) |

使うウェイトと引数の順は [Japanese.cpp の DrawExample](../../tools/preview/game-fonts/Japanese.cpp) で確認できます。外部書体は[検証表](japanese-game-fonts/coverage.md)で縦組みや収録文字を確かめ、[ゲームの素材に追加](#ゲームへの追加)します。

### 鯨の渡る夜

![満月の前を鯨が泳ぐ。右端に章題、左端に「あの夜、空は海になった。」「……聞こえる？」の縦書き](japanese-game-fonts/whale.png)

**[Zen Old Mincho Medium](#物語と明朝)** で章題から最初の台詞までを縦に組みました。右の「鯨の渡る夜」は 78 px。字間を 10 px 広げて、画数の多い「鯨」と細い「の」の間にも空を見せています。

左の語りは 26 px。二列目の書き出しを三字ほど下げると、「……」の縦に続く点から声が聞こえてくるまでに間ができます。細い横線が月に溶け込まないよう、文字を置く両端だけ空を暗くしました。[章扉の描画コード](../../tools/preview/game-fonts/Whale.hpp)

### 流れ星の観測会

![天文部の黒板。観測会の見出し、丸で囲んだ集合時刻、鍵のありかを示す植木鉢の絵、縦書きの日付と日直](japanese-game-fonts/chalkboard.png)

**[Yusei Magic](#手紙と日記)** 一書体で、部員が書き残した連絡をゲームの手がかりにしました。「流れ星の観測会」は 94 px。太い縦線と細い横線が目立つように、見出しを下線ごと 2 度傾けています。

先に見つけてほしい「19:30」は 76 px で丸く囲み、鍵のありかは 38 px で植木鉢の絵の隣に。右端の日付と日直の名前は 34 px の縦書きです。時刻や人名を謎解きに使うときは、小さい表示でも数字や漢字を読み分けられるか確かめます。[黒板の描画コード](../../tools/preview/game-fonts/Chalkboard.hpp)

### ふたごのくまパン

![はちみつとココアのくまパンを載せたお皿。右に新しいレシピの名前、売り値と「お店に並べる」ボタン](japanese-game-fonts/bakery.png)

**[M PLUS Rounded 1c](#m-plus-rounded-1c)** の丸い線端を、くまの耳と店先の日よけに合わせました。品名は ExtraBold 76 px で、クリーム色の縁の太さは文字サイズの 7% です。影を下にずらすと、文字にもパンのような厚みが出ます。

赤いリボンと味の説明は同じ 28 px です。白抜きの「新しいレシピを発見！」を Bold、一歩引いて読ませる説明を Medium にしています。「お店に並べる」は Bold に戻し、大きな品名を読んだ後に次の操作を探しやすくしました。[パン屋の描画コード](../../tools/preview/game-fonts/Bakery.hpp)

### 夜凪交差点

![雨の交差点に立つ赤い傘の人。スマホに「それ、明日の君だよ。」と届き、近づくか引き返すかを選ぶ](japanese-game-fonts/messages.png)

**[LINE Seed JP](#line-seed-jp)** で、送信者の声とプレイヤーの操作を区別しました。会話は Regular 24 px。最後の「それ、明日の君だよ。」だけを同じ太さのまま 28 px にすると、送り主の口調を保ったまま一言を強調できます。

二つの選択肢は同じ 23 px。選択中の「近づく」は Bold と塗りつぶし、もう一方は Regular と枠線です。選択を移したときにボタンが動かないよう、太いほうの文字が入る幅を先に取ります。[メッセージの描画コード](../../tools/preview/game-fonts/Messages.hpp)

### 一瞬で読ませる技名と勝利表示

![左は満月と鳥居の前に佑字の縦の技名、右は集中線に重なるレゲエと Dela Gothic の勝利表示](japanese-game-fonts/combat.png)

- **剣戟の余韻**には [Yuji Syuku](#筆と古書)。左の「雷霆一閃」は 106 px。細い影で筆先を残し、軌跡の終点から離して置きました。「霆」が欠ける M+ 1p で試作したときも、この四字をまとめて替えられます。
- **最後の一撃**には [Dela Gothic One と Reggae One](#漫画と勝負)。右は「逆転勝利！」を 116 px、掛け声を 53 px にしました。太い文字同士がつながりやすいため、勝利表示の `TextStyle::characterSpacing` を 9 px 広げています。
- **ダメージやコンボ**を続けて出すなら、[英数字の見本](game-fonts.md)で数字を別に選べます。装備名と強化値のように続けて読む箇所は、まず和文と同じ書体で組みます。

## 縦書きで差が出る文字

下の比較見本はすべて Siv3D で描きました。右の薄緑の欄を原寸で開くと、右から順に**章題、会話、英数字を含む章番号**を確認できます。

| 使う文 | 見本で確認できたこと | 選ぶときの目安 |
|---|---|---|
| 月夜の喫茶店 | 「月」「喫」「茶」が縦に並ぶと、線の密度や「の」の大きさが目立つ。 | 漢字だけの技名や看板なら、使う文字がそろい、並びが整う書体を候補に残す。 |
| 「ねぇ、もうちょっと……。コーヒー、冷めちゃうよ」 | 全行でかぎ括弧・句読点・長音が縦用の字形に変わり、会話が枠内に収まった。三点リーダーと小書き仮名には差がある。 | 沈黙を「……」で表す縦の台詞では、点が一筋につながる書体を先に試す。 |
| 第12話Ａ棟の鍵 | 半角の 1 と 2 は上下に一字ずつ並ぶ。全角Ａの幅や数字の細さは書体ごとに違う。 | 「12」を一字分に横に並べたい場合は、数字を別に組むか「十二」の表記も検討する。 |

**縦でも「…」の点が横に並ぶ**のは Kaisei Tokumin、Kaisei Decol、Yomogi、Hachi Maru Pop、Mochiy Pop One、Potta One、M PLUS Rounded 1c、Dela Gothic One です。
例えば [明朝の上二段と下二段](japanese-game-fonts/literature.png) で「と」と「。」の間を見比べてください。Dela Gothic One は「ぇょっ」も横と同じ字形番号です。
全書体に縦送りの情報があっても、これらの違いは残ります。

見本の台詞は右上から左へ折り返します。[比較用の描画関数 DrawRow](../../tools/preview/game-fonts/Japanese.cpp) と同じ幅 192 px、高さ 256 px の枠、文字サイズと禁則処理を指定します。

```cpp
const RectF area{ 0, 0, 192, 256 };
const auto result = font(ReadingDirection::TopToBottom, text).draw(area,
    { .size = 26, .wrap = TextWrap::JapaneseStrict, .lineGap = 3 });
```

画面の高さによって改列位置が変わるので、[縦書きの段落](../../docs/renderer2d/text-line.md#縦書きの段落)を実際の枠に入れ、`result.fits()` で全文が収まったか確認します。

## 題字の一字が欠けたら

![霙の降る夜。左は M+ 1p Black で先頭が欠字、中央は霙だけ Noto で細く、右はすべて Noto で同じ太さ](japanese-game-fonts/fallback.png)

「霙の降る夜」を M+ 1p Black で組むと、**「霙」だけが欠けます**。中央では Noto Sans CJK JP Medium を代替に登録しました。読めるようになりますが、先頭だけ線が細く見えます。題字の太さをそろえたいときは、右のように語全体を一書体で組みます。

| 必要な文字 | 先に調べること |
|---|---|
| 物語の題名・地名・技名 | 「闘技場」が出ても、古い看板の「鬪技場」が出るとは限りません。M+ 1p は「闘」を収録し、「鬪」が欠けます。Train One は JIS 第2水準を含まないため、「霙」「霆」「鬪」はいずれも欠けます。 |
| 人名やプレイヤー名 | 「髙」「﨑」「𠮷」をすべて持つ外部候補は Shippori Mincho、Klee One、Mochiy Pop One、M PLUS Rounded 1c、Dela Gothic One。第2水準がそろっていても名前は個別に照合します。 |
| 装備・報酬・ステータス | Dela Gothic One では半角 `+`（U+002B）は出ますが全角 `＋`（U+FF0B）が欠けます。数値を埋めた後の文字列で確認します。 |
| 変更できる名前や長い台詞 | 台本のほか、入力できる文字、翻訳、ランダム生成される接頭辞や単位も確認します。異体字セレクタや結合濁点を含む表記は、原文を保って意図した字形か見比べます。 |

[検証表](japanese-game-fonts/coverage.md) は各ファイルの収録数と特に差が出た文字を示します。単字なら [`font.hasGlyph(U'霙')`](../../Siv3D/include/Siv3D/Font.hpp) を使えます。
文字列版の `hasGlyph()` は入力が単一グリフになるかを調べます。台詞全体では、次のように表示に使うラベルから担当書体を調べます。

```cpp
# include <Siv3D.hpp>

void Main()
{
    const Font title{ FontMethod::MSDF, 64, Typeface::Black };
    const Font alternate{ FontMethod::MSDF, 64, Typeface::CJK_Regular_JP };
    if (!title.addFallback(alternate)) { return; }

    const auto label = title(U"霙の降る夜");
    for (const auto& g : label.resolvedGlyphs())
    {
        const auto part = label.text().substr(g.pos, g.endPos - g.pos);
        if (g.glyphIndex == GlyphIndexNotdef) { Print << U"欠字　位置 " << g.pos << U"　" << part; }
        else if (g.fontIndex != 0) { Print << part << U"　" << title.getGlyphFont(g).familyName(); }
    }

    while (System::Update())
    {
        label.drawAt(Scene::Center());
    }
}
```

この一行では「霙」だけに代替書体名が出ます。改行やタブを含む台本では、制御文字に割り当てられる番号 0 を欠字の集計から除きます。
代替前の状態だけを調べるには `font.getResolvedGlyphs(text, {}, EnableFontFallback::No)` を使えます。[原文範囲と担当書体](../../docs/renderer2d/text-layout.md#字形の番号と担当書体)

## 同じ原稿で比べる

[標準書体](#標準書体) ・ [LINE Seed JP](#line-seed-jp) ・ [物語と明朝](#物語と明朝) ・ [筆と古書](#筆と古書) ・ [手紙と日記](#手紙と日記) ・ [丸みと遊び](#丸みと遊び) ・ [M PLUS Rounded 1c](#m-plus-rounded-1c) ・ [漫画と勝負](#漫画と勝負) ・ [端末と看板](#端末と看板)

各行の書体名を除き、その書体だけを使っています。描画は MSDF、基本サイズ 64、余白 12。小さい文字は PNG を原寸で開いてください。

- **左の明るい面**で題字 64 px、会話 26 px、操作表示 16 px を見ます。「の」の大きさや「ねぇ」の間隔で声の印象が変わります。
- **中央の暗い面**で縁と影を付けた「逆転勝利！」68 px、素の「まだまだっ！」44 px、操作表示 20・16 px を比べます。装備の「備」や「鍵」、濁点、分数の区切りが見分けられるか確認します。
- **右の縦組み**は章題 36 px、会話 26 px、章番号 24 px。表は画像と同じ順です。用途の提案は、このサイズと文面での見え方を基にしています。

### 標準書体

![M+ 1p Regular、Bold、Black と Noto Sans CJK JP Medium の比較](japanese-game-fonts/bundled.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| M+ 1p Regular | 会話ログや設定画面。線が細く、16 px の「装備」と数値の周りに空きが残る。 |
| M+ 1p Bold | 戦闘中の選択肢。Regular より背景に負けにくく、Black より「喫」の内側が開く。 |
| M+ 1p Black | 短い達成表示。仮名にも重みが出る。16 px では「鍵」の細部が詰まる。 |
| Noto Sans CJK JP Medium | 固有名詞の多い図鑑や縦の語り。大小の仮名が見分けやすく、今回の人名・難字もそろう。 |

[指定方法と検証表](japanese-game-fonts/coverage.md#標準書体) の `CJK_Regular_JP` は標準素材がそろった状態で使った書体です。素材を削った構成では [選ばれるファイル](../../Siv3D/src/Siv3D/Font/TypefaceUtility.cpp) が変わります。

### LINE Seed JP

![LINE Seed JP の Thin、Regular、Bold、ExtraBold。同じ台詞と HP 表示を横組みで、章題と会話を縦組みで比較](japanese-game-fonts/line-seed-jp.png)

[夜凪交差点](#夜凪交差点)では、スマホの会話を **Regular**、送信者名や未読件数を **Bold** にしています。

| ウェイト | 向いている場面と見分け方 |
|---|---|
| Thin | 静かな章の始まりやエンドロール。大きな「月夜」の細い線が際立つ。16 px では暗い背景の「鍵」や数値が淡くなる。 |
| Regular | トーク画面や装備の説明。16 px でも「備」の内側が開き、和文と「HP 85/120」を続けて読みやすい。 |
| Bold | 選択中の項目や戦闘中の残り HP。数字と記号にも太さが出て、ExtraBold より「喫」の細部が残る。 |
| ExtraBold | 短い勝利表示やイベント名。縁取りの中でも字面が大きく、16 px の「装備」では線が詰まりやすい。 |

4 ウェイトとも縦の「……」は点が一列に並び、「コーヒー」の長音も縦になります。JIS 第1・第2水準は全字を収録しています。
人名の「髙」はありますが、「﨑」「𠮷」は欠けるので、入力できる名前には[代替書体](#題字の一字が欠けたら)も用意します。
[LINE Seed JP のファイル・容量・検証結果](japanese-game-fonts/coverage.md#line-seed-jp) ・ [配布元の書体紹介](https://seed.line.me/index_jp.html)

### 物語と明朝

![しっぽり明朝、Zen Old Mincho、Kaisei Tokumin、Kaisei Decol。下二段は縦の三点リーダーが横向き](japanese-game-fonts/literature.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| Shippori Mincho SemiBold | 怪談や歴史物の章題。払いの細さに対して「喫」の縦線が強い。縦の「……」が一筋に通る。 |
| Zen Old Mincho Medium | [幻想譚の章扉](#鯨の渡る夜)や静かな探索の地の文。しっぽり明朝より軽く、「！」が直立する。長い台詞と控えめな選択肢に。 |
| Kaisei Tokumin Bold | 大正風の広告や謎解きのカード。横線の先の丸い点とふくらんだ仮名に注目。 |
| Kaisei Decol Bold | 魔法雑貨の店名。上の Tokumin と漢字がよく似ているので、「まだまだっ！」の「ま」の線や傾きで選ぶ。 |

[明朝のファイル・容量・検証結果](japanese-game-fonts/coverage.md#物語と明朝)

### 筆と古書

![佑字の肅・舞・朴と New Tegomin。漢字の多い題字と仮名の掛け声の違い](japanese-game-fonts/brush.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| Yuji Syuku（佑字 肅） | 道場の看板、剣技の名前。漢字が大きく、仮名にも筆の止めが残る。 |
| Yuji Mai（佑字 舞） | 旅の歌、雅な人物の手紙。縦の「ねぇ」と掛け声の「ま」が細く流れる。数字も曲線が強い。 |
| Yuji Boku（佑字 朴） | 宿場の品書き、親しみのある語り。横に広い「の」と傾いた「！」。「×12」の 1 が 7 に見えやすいので、価格に使うなら両方を並べて確認する。 |
| New Tegomin | 怪異の記録、古い活版の断片。輪郭が不揃いで細い横線が残る。小さな操作説明には別の候補を。 |

[佑字の三種は漢字を共有します](https://github.com/Kinutafontfactory/Yuji/blob/master/README-JP.md)。漢字だけの技名では差が出にくいので、同じ人物の掛け声を並べて選びます。
[筆と古書のファイル・容量・検証結果](japanese-game-fonts/coverage.md#筆と古書)

### 手紙と日記

![クレー、Yomogi、Yusei Magic、Hachi Maru Pop の線の太さと感嘆符の比較](japanese-game-fonts/letters.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| Klee One SemiBold | 便箋、観察日誌。細い筆跡でも「喫茶店」の形が整い、縦の長音や点も自然につながる。 |
| Yomogi | 余白に鉛筆で残したヒント。細く均一な線で仮名の間が広い。16 px の白抜きは淡く見える。 |
| Yusei Magic | [教室の黒板](#流れ星の観測会)、店頭の手書き札。縦線が太く仮名が詰まる。同じ高さの縦組みで「冷め」まで二列目に入る。 |
| Hachi Maru Pop | 交換日記、シール帳。感嘆符の点がハートになる。緊急警告の記号にも同じ形が出る点に注意。 |

[手紙のファイル・容量・検証結果](japanese-game-fonts/coverage.md#手紙と日記)

### 丸みと遊び

![Zen Maru Gothic、Kiwi Maru、Mochiy Pop One、Potta One の丸みと太さの比較](japanese-game-fonts/round.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| Zen Maru Gothic Bold | 動物の吹き出しや買い物メニュー。「月」「店」の角が深く丸まり、太さが均一。 |
| Kiwi Maru Medium | 料理や園芸の図鑑。丸い端を残して線が軽くなり、「装備」の内側に余裕がある。 |
| Mochiy Pop One | お菓子の報酬、弾む掛け声。漢字はどっしり、仮名は傾きがあり、「だ」の濁点も太い。 |
| Potta One | 玩具のパッケージやお祭り。大きな漢字に小さな仮名が踊る。16 px の「鍵」では線がつながる。 |

[丸みのある書体のファイル・容量・検証結果](japanese-game-fonts/coverage.md#丸みと遊び)

### M PLUS Rounded 1c

![M PLUS Rounded 1c の Thin から Black まで。同じ台詞、装備と HP、縦の「……」を7段で比較](japanese-game-fonts/m-plus-rounded-1c.png)

喫茶店の経営ゲームなら、品名を **Medium**、価格を **Bold**、今日のおすすめを **ExtraBold** で試します。
「月」「店」の角や「茶」の線端に丸みが残るので、[パン屋のレシピ画面](#ふたごのくまパン)のように細かな操作表示から大きな見出しまで雰囲気をそろえられます。

| ウェイト | 向いている場面と見分け方 |
|---|---|
| Thin | 静かなオープニングの大きな題字。16 px の「鍵」や、太い縁の中の細い線は背景に溶け込みやすい。 |
| Light | 余白の広いメニューや短い独白。「喫」の中に空きがあり、Thin より「！」の点が見える。 |
| Regular | 長めの会話やアイテム説明。26 px の台詞では濁点と仮名の間に空きがある。 |
| Medium | 品名や持ち物の一覧。16 px の白抜きで Regular より「装備」と数字がはっきりする。 |
| Bold | 価格や選択肢。20 px の「HP 85/120」で数字に太さが出て、分数の区切りも追いやすい。 |
| ExtraBold | 目玉商品の札や達成表示。「まだまだっ！」の丸い線端が目立ち、Black より漢字の内側に余裕がある。 |
| Black | 短い掛け声やタイトルロゴ。64 px の「月夜」はどっしり見える。小さな「鍵」は線が詰まる。 |

**縦の会話では「……」に注意。** 全ウェイトで「コーヒー」の長音は縦になりますが、三点リーダーは縦用の字形に替わっても横三点が二段に並びます。
間を一筋の点で見せたい場合は [Zen Maru Gothic や Kiwi Maru](#丸みと遊び) と比べます。

JIS 第1水準は全字、第2水準は 3,390 字中 1,943 字を収録しています。「渡辺」「渡邊」はそろいますが、「渡邉」の「邉」は欠けます。
[標準の M+ 1p](#標準書体) にはある字なので、丸ゴシックに替えるときは人名を再確認します。
[M PLUS Rounded 1c のファイル・容量・検証結果](japanese-game-fonts/coverage.md#m-plus-rounded-1c)

### 漫画と勝負

![Dela Gothic One、レゲエ、ロックンロール、ランパートの縁取りと小サイズの比較](japanese-game-fonts/action.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| Dela Gothic One | 一枚絵に重ねる大きな勝敗。太く平たい字面で、字間を広げても「勝」の中は狭い。縦の長文より短い横の決め台詞に。 |
| Reggae One | 漫画の叫び、必殺技。尖った先端が特徴。縦の「……」も小さな三角の連なりに見える。 |
| RocknRoll One | 音楽ゲームの判定、明るい対戦。斜めの線と丸い点が混ざり、Reggae より「まだまだっ！」が穏やか。 |
| Rampart One | 立体看板やステージロゴ。元の字に側面があり、暗い背景に縁を加えると側面の色まで変わって見える。 |

[漫画と勝負のファイル・容量・検証結果](japanese-game-fonts/coverage.md#漫画と勝負)

### 端末と看板

![DotGothic16、Stick、Train One、Zen Kaku Gothic New、WDXL Lubrifont JP N の英数字混じりの表示と縦書き](japanese-game-fonts/digital.png)

| 書体 | 向いている場面と見分け方 |
|---|---|
| DotGothic16 | 古い端末や携帯電話の通信。16 px の MSDF では細い線が灰色に見える。固定サイズでは Bitmap でも試し、最終倍率で選ぶ。 |
| Stick | 異星の標識、仕掛けの暗号。直線をずらして組んだような字形。数字も独特で、瞬時に読む HP は別に描きたい。 |
| Train One | ネオンの駅名や舞台タイトル。二重線の間に背景が抜ける。小型 UI では線が重なり、第2水準の字も補う必要がある。 |
| Zen Kaku Gothic New Bold | 現代の案内板、SF の操作盤。直線的で「鍵」「HP」「85/120」の太さがそろう。派手な題字と組み合わせやすい。 |
| WDXL Lubrifont JP N | 近未来の駅や港の行先表示。縦長の字に丸い角があり、「月」「店」と数字の形がよく合う。16 px の「鍵」は線が詰まる。 |

[端末と看板のファイル・容量・検証結果](japanese-game-fonts/coverage.md#端末と看板)

#### WDXL Lubrifont JP N

![湾岸線の最終列車。時刻と矢印の間に「海底都市中央行き」の8字を大きく収めた発車案内](japanese-game-fonts/departures.png)

時刻と矢印の間に「海底都市中央行き」を 92 px で収めました。行先・時刻・番線には WDXL Lubrifont JP N、上段の「発車案内」と英字の補足には標準の M+ 1p Medium を使っています。

- **横幅に制約があるとき**は、[比較見本](japanese-game-fonts/digital.png)の下二段を見比べます。「月夜の喫茶店」の配置幅を `font(U"月夜の喫茶店").region(64).w` で測ると Zen Kaku Gothic New Bold は 384 px、WDXL は約 291 px でした。縦組みの高さはどちらも 384 px です。
- **動く時計や得点**では桁の位置に注意します。WDXL の 64 px で「111」は約 51 px、「888」は約 98 px。各桁の中心を固定すると数字が変わっても隣の桁が動きません。

## ゲームへの追加

外部書体は **Siv3D に同梱されていません**。[検証表](japanese-game-fonts/coverage.md) の書体名をウェイトまで指定すると、必要な TTF と OFL だけを取得して検証し、保存先を表示できます。リポジトリのルートで実行します。

```sh
python3 tools/preview/game-fonts/generate.py --japanese --fetch-only "LINE Seed JP Regular" "LINE Seed JP Bold"
```

取得元と SHA-256 は [japanese.json](../../tools/preview/game-fonts/japanese.json) の `name` で引けます。上の例では、表示された 3 ファイルをアプリの `font/lineseedjp/` に置き、[夜凪交差点](#夜凪交差点)の会話と選択肢に使う書体をループの外で用意します。

```cpp
const Font regular{ FontMethod::MSDF, 64, 12, U"font/lineseedjp/LINESeedJP-Regular.ttf" };
const Font bold{ FontMethod::MSDF, 64, 12, U"font/lineseedjp/LINESeedJP-Bold.ttf" };
```

[単独作例の実行](../README.md#単独作例をビルドして実行)では独自素材は自動でコピーされないので、試すときは絶対パスも使えます。

[Google Fonts の配布条件](https://github.com/google/fonts#license) はファミリーごとに確認します。この見本に使った外部ファイルはすべて SIL Open Font License 1.1 です。

- **PNG に描いた題字や画面**は、その画像にフォントのライセンスを付けずに利用できます。[OFL FAQ 1.1](https://openfontlicense.org/ofl-faq/)
- **TTF をゲームと一緒に配布**するときは、書体ごとに著作権表示とライセンス全文を添えます。例えば各書体のフォルダに元の `OFL.txt` を置きます。フォントを改変して配る際は予約フォント名の指定も確認します。[OFL 1.1 原文](https://openfontlicense.org/open-font-license-official-text/)

[見本と検証表を再生成する](../../tools/preview/game-fonts/README.md#日本語の見本と検証表)
