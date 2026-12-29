# 日本語書体の収録文字と縦書き

[場面と用途から選ぶ](../japanese-game-fonts.md) ・ [測定と再生成](../../../tools/preview/game-fonts/README.md#日本語の見本と検証表)

書体名から見本に使った TTF、OFL から同じ版の著作権表示とライセンスを開けます。容量は TTF 単体です。
標準書体の欄には `Typeface` の指定を示します。各表は見本の上から順に並んでいます。

- 第1・第2は JIS X 0208 の各水準で主書体にある文字数です。追加の7字「霙霆鬪髙﨑𠮷＋」は欠ける字だけを記載しました。
- 縦送りは縦用のメトリクスの有無、同一番号は `「」、。ー…ぇょっ` のうち縦でも字形番号が変わらない文字です。
- 縦の「…」は縦組みで選ばれた輪郭の縦横比です。番号が変わっても点が横に並ぶ例は [M PLUS Rounded 1c](m-plus-rounded-1c.png) で確認できます。

## 標準書体

[原寸見本](bundled.png)

| 書体 | Typeface | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| M+ 1p Regular | `Regular` | 2965 | 2264 | 霙霆鬪 | あり | 縦長 | なし |
| M+ 1p Bold | `Bold` | 2965 | 2264 | 霙霆鬪 | あり | 縦長 | なし |
| M+ 1p Black | `Black` | 2965 | 2264 | 霙霆鬪 | あり | 縦長 | なし |
| Noto Sans CJK JP Medium | `CJK_Regular_JP` | 2965 | 3390 | なし | あり | 縦長 | なし |

## LINE Seed JP

[原寸見本](line-seed-jp.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [LINE Seed JP Thin](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/LINESeedJP-Thin.ttf) | 3.56 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [LINE Seed JP Regular](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/LINESeedJP-Regular.ttf) | 3.49 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [LINE Seed JP Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/LINESeedJP-Bold.ttf) | 3.60 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [LINE Seed JP ExtraBold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/LINESeedJP-ExtraBold.ttf) | 3.43 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/lineseedjp/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |

## 物語と明朝

[原寸見本](literature.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [Shippori Mincho SemiBold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/shipporimincho/ShipporiMincho-SemiBold.ttf) | 8.25 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/shipporimincho/OFL.txt) | 2965 | 3390 | なし | あり | 縦長 | なし |
| [Zen Old Mincho Medium](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenoldmincho/ZenOldMincho-Medium.ttf) | 5.25 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenoldmincho/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Kaisei Tokumin Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kaiseitokumin/KaiseiTokumin-Bold.ttf) | 4.16 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kaiseitokumin/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 横長 | … |
| [Kaisei Decol Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kaiseidecol/KaiseiDecol-Bold.ttf) | 4.09 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kaiseidecol/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 横長 | … |

## 筆と古書

[原寸見本](brush.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [Yuji Syuku](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujisyuku/YujiSyuku-Regular.ttf) | 8.04 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujisyuku/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Yuji Mai](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujimai/YujiMai-Regular.ttf) | 8.10 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujimai/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Yuji Boku](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujiboku/YujiBoku-Regular.ttf) | 8.13 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yujiboku/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [New Tegomin](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/newtegomin/NewTegomin-Regular.ttf) | 7.11 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/newtegomin/OFL.txt) | 2965 | 3390 | 髙﨑𠮷 | あり | 縦長 | なし |

## 手紙と日記

[原寸見本](letters.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [Klee One SemiBold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kleeone/KleeOne-SemiBold.ttf) | 8.49 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kleeone/OFL.txt) | 2965 | 3390 | なし | あり | 縦長 | なし |
| [Yomogi](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yomogi/Yomogi-Regular.ttf) | 3.86 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yomogi/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 横長 | … |
| [Yusei Magic](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yuseimagic/YuseiMagic-Regular.ttf) | 2.99 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/yuseimagic/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Hachi Maru Pop](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/hachimarupop/HachiMaruPop-Regular.ttf) | 4.18 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/hachimarupop/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 横長 | … |

## 丸みと遊び

[原寸見本](round.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [Zen Maru Gothic Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenmarugothic/ZenMaruGothic-Bold.ttf) | 3.60 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenmarugothic/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Kiwi Maru Medium](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kiwimaru/KiwiMaru-Medium.ttf) | 4.89 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/kiwimaru/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [Mochiy Pop One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mochiypopone/MochiyPopOne-Regular.ttf) | 4.92 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mochiypopone/OFL.txt) | 2965 | 3390 | なし | あり | 横長 | … |
| [Potta One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/pottaone/PottaOne-Regular.ttf) | 4.69 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/pottaone/OFL.txt) | 2965 | 3390 | 髙﨑𠮷 | あり | 横長 | … |

## M PLUS Rounded 1c

[原寸見本](m-plus-rounded-1c.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [M PLUS Rounded 1c Thin](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Thin.ttf) | 2.77 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c Light](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Light.ttf) | 3.14 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c Regular](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Regular.ttf) | 3.23 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c Medium](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Medium.ttf) | 3.27 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Bold.ttf) | 3.38 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c ExtraBold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-ExtraBold.ttf) | 3.46 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |
| [M PLUS Rounded 1c Black](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/mplusrounded1c/MPLUSRounded1c-Black.ttf) | 3.47 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/roundedmplus1c/OFL.txt) | 2965 | 1943 | 霙霆鬪 | あり | 横長 | なし |

## 漫画と勝負

[原寸見本](action.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [Dela Gothic One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/delagothicone/DelaGothicOne-Regular.ttf) | 2.39 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/delagothicone/OFL.txt) | 2965 | 3390 | ＋ | あり | 横長 | …ぇょっ |
| [Reggae One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/reggaeone/ReggaeOne-Regular.ttf) | 2.05 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/reggaeone/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [RocknRoll One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rocknrollone/RocknRollOne-Regular.ttf) | 2.56 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rocknrollone/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [Rampart One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rampartone/RampartOne-Regular.ttf) | 3.55 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/rampartone/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |

## 端末と看板

[原寸見本](digital.png)

| 書体 | MiB / 配布条件 | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |
|---|---|---:|---:|---|---|---|---|
| [DotGothic16](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/dotgothic16/DotGothic16-Regular.ttf) | 1.97 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/dotgothic16/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [Stick](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/stick/Stick-Regular.ttf) | 2.11 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/stick/OFL.txt) | 2965 | 3390 | 﨑𠮷 | あり | 縦長 | なし |
| [Train One](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/trainone/TrainOne-Regular.ttf) | 2.05 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/trainone/OFL.txt) | 2965 | 0 | 霙霆鬪髙﨑𠮷 | あり | 縦長 | なし |
| [Zen Kaku Gothic New Bold](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenkakugothicnew/ZenKakuGothicNew-Bold.ttf) | 2.21 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/zenkakugothicnew/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
| [WDXL Lubrifont JP N](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wdxllubrifontjpn/WDXLLubrifontJPN-Regular.ttf) | 9.87 [OFL](https://github.com/google/fonts/blob/ba5b6e57f9ba58c967fbe54dafb5eaa12fcc77c9/ofl/wdxllubrifontjpn/OFL.txt) | 2965 | 3390 | 𠮷 | あり | 縦長 | なし |
