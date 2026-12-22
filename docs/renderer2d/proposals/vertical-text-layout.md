# 縦書きの拡張候補

**未採用。** 初版の[縦書き段落](../text-line.md#縦書きの段落)は通常文の矩形ラベルと `TextLayout` で扱う。以下の追加機能は使い方を比較してから判断する。[ルビ](text-rendering.md#組版と編集)と[段落内の双方向処理](text-rendering.md#段落内の双方向処理)は独立して検討する。

## 書式付きラベルの読み方向

書式や画像を含む手紙を保持し、枠の右端に合わせるには、現在は次のように書ける。

```cpp
const TextLayout layout{ font, richText, {
    .width = area.w, .height = area.h, .direction = ReadingDirection::TopToBottom
} };
layout.draw(area.tr().movedBy(-layout.width(), 0));
```

選択や部分表示を使わない場合には、通常文と同じ `font(ReadingDirection::TopToBottom, richText).draw(area)` も候補になる。[DrawableRichText](../../../Siv3D/include/Siv3D/DrawableRichText.hpp) に読み方向を持たせる前に、位置指定の `draw(pos)` と `drawBase(pos)` の起点を決める。通常文では先頭列上端、配置を保持する `TextLayout` では実寸の左上を使う。[アンカー](../text-layout.md#縦書きの計測と描画)を省略した場合と指定した場合を並べて比べる。

## 枠の高さだけを変える場合

`setWidthLimit()` は縦書きでも物理幅を変更する。上下に伸縮する枠で高さだけを変える場合、現在は次のように他の制限を保てる。

```cpp
auto limits = layout.constraints();
limits.height = area.h;
layout.reflow(limits);
```

`layout.setHeightLimit(area.h)` を追加するかは、幅と高さを一緒に更新する `layout.reflow({ .width = area.w, .height = area.h })` も含めて可変枠で比較する。幅と高さを個別に設定すると再配置が 2 回になる点に注意する。

## 数字と欧文の向き

短い数字の縦中横と、連続する欧文の自動回転は別々に検討する。例えば「12月」の数字を 1 字分に収めるとき、禁則・省略の境界、数字の間に置くキャレット、部分表示の単位を決める。縦方向の字形置換済みの約物や長音、直立させる画像の向きを保ち、原文範囲とコピー結果も比較する。
