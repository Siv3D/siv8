# OKLab 補間のグラデーションと配色の編集案

未採用。対象リリースは未定。[OKLab の値型と sRGB 変換](../../../Siv3D/include/Siv3D/OKLab.hpp)は利用できる。
ここでは、既存の描画結果を維持しながら図形の塗りで補間方式を選べるようにする案と、
明度や色相を優先する色域変換を独立した操作として追加する案を扱う。

## 図形の塗りとグラデーション

[葉と入場券の例](../../../app-dev/guides/paths.md#配色と模様の位置を決める)のように、一度作った配色を線形と放射の両方で使う。
赤から緑へ移るゲージと発光部を同じ配色にするなら、次のように書ける。

```cpp
const ColorGradient::Stop stops[] = {
    { 0.0, Palette::Red },
    { 1.0, Palette::Lime },
};
const GradientRamp rgb{ stops };                             // 既存。補間率 0.5 で #808000
const GradientRamp ink{ stops, ColorInterpolation::OKLab }; // 提案。補間率 0.5 で #D0A800

// 描画ループ内。軸や中心が動いても ink を使い回せる
RectF{ 40, 40, 240, 24 }.draw(ink.linear({ 40, 40 }, { 280, 40 }));
Circle{ 160, 160, 72 }.draw(ink.radial({ 160, 160 }, 72));
```

[GradientRamp](../../../Siv3D/include/Siv3D/GradientRamp.hpp) は配色を保持し、
`linear()` と `radial()` は配置を指定した [Brush2D](../../../Siv3D/include/Siv3D/Brush2D.hpp) を返す。
配色の構築時に補間方式を決めれば、図形の塗り・枠・線・メッシュで同じ方式を使え、各描画 API に引数を増やさずに済む。

- 既存のコンストラクタを維持し、初期化リストと `span` の両方に、配色の後で `ColorInterpolation` を指定する形を追加する。
  `RGB` は従来の格納値での補間、`OKLab` は未乗算の sRGB 入力を OKLab に変換して補間する。2 色でも指定できる。
  色空間は入力と出力の約束で決め、描画先のテクスチャ形式から推測しない。
- [2 色の Pattern](../../renderer2d/patterns.md#two-color-gradients)、頂点色、単色の描画は変更しない。
  [ColorGradient](../../../Siv3D/include/Siv3D/ColorGradient.hpp) の未乗算 RGBA 補間も維持する。
  画像生成に同じ指定を広げる場合は、未乗算のまま評価する用途と、塗りの画素を再現する用途を分けて判断する。

### 半透明の塗り

不透明な赤から透明な青へ移る塗りは、中央で半透明の赤になる。透明な端の RGB が縁ににじまないよう、
現行の[アルファ乗算後に補間する考え方](../../renderer2d/patterns.md#two-color-gradients)を OKLab にも適用する。

1. 未乗算の sRGB を OKLab に変換する。区間内の位置を `t`、両端のアルファを `α0, α1` とする。
2. `α = (1 - t) * α0 + t * α1` が 0 なら透明黒を返す。正なら `t * α1 / α` で両端の OKLab 座標を補間する。
3. 単色の `toColorF()` と同じ規則で sRGB に戻し、RGB に α を乗算して既存の色倍率・加算・合成に渡す。

これで両端のアルファが同じ正の値なら、色は通常の OKLab 補間と一致する。
値型の `lerp` は透明なキーにも色を保持できるように、アルファを独立に補間する。

## 実装と採用の順序

### 1. 基準色と描画の準備

[半透明の塗り](#半透明の塗り)の式と公開の OKLab を使って、倍精度の参照色を生成する。
GPU 側の最適化とは独立に計算する。

### 2. GradientRamp の描画

色の位置を全て残し、画素ごとに区間内の色を計算する専用ピクセルシェーダーを第一候補とする。
既存の [Metal](../../../macOS/App/engine/shader/metal/2d.metal) と [D3D11](../../../WindowsDesktop/App/engine/shader/d3d11/2d.hlsl)
の頂点処理、配置、区間探索、色の合成を共有する。[描画の登録時](../../../Siv3D/src/Siv3D/Renderer2D/Renderer2DDrawSubmission.hpp)に方式を選び、
従来のシェーダーに画素ごとの分岐や変換を足さない。

- [配色の準備](../../../Siv3D/src/Siv3D/Renderer2D/SivGradientRamp.cpp)で各色を一度変換し、座標 3 成分にアルファを乗算してアルファとともに格納する。
  [現在の転送量](../../renderer2d/patterns.md#multi-stop-gradients)を維持する。1 点につき `float4` が 2 個、最大 128 点で 4096 バイト。
- 逆変換の最初の行列積は線形なので、補間の前に計算できる。最適化する場合は LMS の各成分の立方根にアルファを乗算して
  格納し、画素側ではアルファが正なら除算、各成分の 3 乗、線形 RGB への行列積、表示変換を行う。
  格納形式は公開せず、直接計算との誤差と費用で選ぶ。
- OKLab で求めた中間色を等間隔に並べ、既存の RGB 補間でつなぐ近似では短い区間を失うことがある。
  不透明な純赤から純緑へ両端を含む 128 色を等間隔に置き、4,097 か所で直接評価と比較した試算でも、
  量子化前の最大成分差は約 3.8/255。元の指定が 128 点なら追加する余地もない。

### 3. 描画の採用条件

- [既存の画素・描画回数テスト](../../../Test/Test_GradientRamp.cpp)を基に、両バックエンドで CPU 参照色と比較する。
  不透明と半透明、両端透明、1 点と 128 点、位置 0.499・0.500・0.501 の細い帯、軸長と半径が 0 の場合を含める。
  通常の 8 ビット出力では各成分の差 1 階調以内を目標とし、境界の座標誤差は色の変換誤差と分けて調べる。
- [配置の作例](../../../Test/Manual/GradientMapping.md)で軸・中心・UV を動かし、暗い背景と明るい背景で縁や色の跳びを確認する。
  同じ配色を使う線形と放射の連続描画、方式の切り替え、カスタムシェーダーと定数の復元も調べる。
- [両環境でシェーダーを登録](../../renderer2d/patterns.md#backend-shader-maintenance)し、Release で配色の構築・再利用時の CPU 費用と、
  小さな UI・全画面・重ね描きでの GPU 時間を分けて測る。従来の描画や配色の再利用が遅くなる場合は描画側の公開を保留する。

## 配色の編集

### 色域外のクロマを下げる場合

[現在の表示変換](../../../Siv3D/include/Siv3D/OKLab.hpp)は、直接指定・補間・配色のどれで作った座標にも同じ規則を適用する。
各成分の制限によって色域境界で色の変化が平坦になったり、明度や色相がずれたりすることがある。
次は[共通の変換式](../../../Siv3D/src/Siv3D/OKLab/OKLabConversion.hpp)を使い、表示時の処理だけを変えた試算。

| OKLab 上の操作 | RGB 各成分を制限 | 宝石用のクロマ低減 | 無彩色を基準にした試作 |
|---|---|---|---|
| 純青の L を 0 に変更 | `#1E005F` | `#000000` | `#000000` |
| 純青の L を 1 に変更 | `#8EEFFF` | `#FFFFFF` | `#FFFFFF` |
| 純赤の色相を +60° 回転 | `#C57500` | `#A78300` | `#A78300` |
| 純緑から純青へ 50% 補間 | `#00AABF` | `#00A5B4` | `#00A5B4` |
| 純青から白へ 0.1% 補間 | `#0002FF` | `#0031E6` | `#0002FF` |

L だけを 0 や 1 に変えても、a と b が残ると RGB の制限後に色が残る。端点だけ黒と白に置き換えても、その直前で色が跳ぶ。
また純青付近では L と h を固定して C を減らすと、いったん色域を出てから再び入ることがある。
宝石用の二分探索はわずかな変化で別の境界を選ぶため、アニメーションの既定には向かない。

試作では [CSS Color 4 の Ray Trace](https://www.w3.org/TR/css-color-4/#GMA-Raytrace) を参考に、起点を同じ L の無彩色に固定した。
色域外での過大な初期クロマを抑えるため、試験用に C の上限を `min(0.7 * L, 1.0 / 3, 7 * (1 - L))` とした。
線形 RGB の立方体との交点を求め、そのクロマと元の L・h から次の方向を決める。交点の計算は最大 4 回。
この上限と反復数は調整候補で、公開仕様には含めない。

明度と色相を優先する変換は、配色を作るときに明示的に選ぶ追加候補とする。
明度変更、クロマ変更、色相回転の便利関数も、この変換と併せて検討する。
純青の明度、純緑の色相、青付近のクロマを連続的に動かし、量子化前の明度誤差、隣接色の距離、クロマの逆行を確認する。
試作でも L = 0.45、h = 264° 付近では指定した C を増やすと表示色の C がわずかに下がる区間が残った。
[局所的なクリッピングを許す方式](https://www.w3.org/TR/css-color-4/#GMA-Binary-local-MINDE)も含め、見た目と色域外での費用を比較して決める。

### 色相を保持する型とカラーピッカー

`OKLab` に変換すると無彩色では元の色相が失われ、回転数も残らない。
`OKLCH` を独立させると、たとえば `OKLCH{ 0.72, 0.0, 240.0 }.withC(0.1)` のように無彩色の間も選んだ色相を保持できる。
色相を複数回転させる演出でも、各キーに角度をそのまま書ける。
採用する場合は [`HSV`](../../../Siv3D/include/Siv3D/HSV.hpp) に合わせ、350° から 10° の中点を
`lerp` では 180°、`lerpShortestHue` では 360° とする案を比較する。

[OKHSL と OKHSV](https://bottosson.github.io/posts/colorpicker/) は sRGB 色域に合わせて彩度を 0～1 で指定できる。
色相を変えても知覚的な明度を保ちたいなら OKHSL、HSV に近い操作で鮮やかな色を選びたいなら OKHSV が候補になる。
どちらも色相ごとの色域境界の計算と暗部の補正が加わる。青付近の微小なはみ出しには
[Godot の変換](https://github.com/godotengine/godot/blob/4.7-stable/core/math/color.cpp#L236-L257)のように最終出力を制限する方法がある。

どちらも h を度で指定する場合、純赤は HSV の 0° に対して約 29° になる。
[既存スライダー](../../../Siv3D/src/Siv3D/SimpleGUI/SimpleHueSlider.cpp)の色相をそのまま渡すと、色帯やつまみと選択色が一致しない。
専用ピッカーで色帯と色面をそろえ、黒や灰色から色を戻す操作と、色相が変わるまで色面を再利用する場合の費用を比較して採否を決める。

## 他のゲームエンジンでの公開範囲

| エンジン | 色の指定と補間 |
|---|---|
| Unity 6 | [色の入力は RGB・HSV](https://docs.unity3d.com/6000.4/Documentation/Manual/InspectorColorPicker.html)。グラデーションでは [`PerceptualBlend`](https://docs.unity3d.com/6000.5/Documentation/ScriptReference/GradientMode.PerceptualBlend.html) で OKLab 補間を選べる。[入力キーの色空間](https://docs.unity3d.com/6000.5/Documentation/ScriptReference/Gradient-colorSpace.html)は別に指定する。 |
| Godot 4.7 | [Gradient](https://docs.godotengine.org/en/4.7/classes/class_gradient.html#class-gradient-property-interpolation-color-space) は既定の sRGB に加え、線形 sRGB と OKLab を選べる。色の生成には [`Color.from_ok_hsl()`](https://docs.godotengine.org/en/4.7/classes/class_color.html#class-color-method-from-ok-hsl)、編集には [ColorPicker の OKHSL モード](https://docs.godotengine.org/en/4.7/classes/class_colorpicker.html#class-colorpicker-constant-mode-okhsl) がある。 |
| Bevy 0.20.1 | [OKLab・OKLCH・OKHSL・OKHSV などを別々の値型で公開](https://docs.rs/bevy_color/latest/bevy_color/)。[UI グラデーション](https://github.com/bevyengine/bevy/blob/v0.20.1/crates/bevy_ui/src/gradients.rs#L670-L693)の既定は OKLab。[色のアニメーション例](https://bevy.org/examples/animation/color-animation/)では制御点を先に `Oklaba` に変換して曲線を評価する。 |
| Unreal Engine | [`FLinearColor`](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/FLinearColor) は HSV 変換と `LerpUsingHSV` を公開。この型の公開メンバには OKLab 系の操作は見当たらない。 |

### グラデーションの色域をどこで制限するか

| 補間する経路 | 色域外の成分の扱い |
|---|---|
| Godot | [OKLab からの逆変換](https://github.com/godotengine/godot/blob/4.7-stable/scene/resources/gradient.h#L108-L117)では範囲を制限しない。[GradientTexture1D](https://github.com/godotengine/godot/blob/4.7-stable/scene/resources/gradient_texture.cpp#L98-L139) は既定の [8 ビット化](https://github.com/godotengine/godot/blob/4.7-stable/core/math/color.h#L228-L234)で各成分を制限し、`use_hdr` が有効なら浮動小数点のまま格納する。 |
| Bevy | [UI の OKLab 補間](https://github.com/bevyengine/bevy/blob/v0.20.1/crates/bevy_ui_render/src/gradient.wesl#L193-L225)から[線形 RGB に戻す処理](https://github.com/bevyengine/bevy/blob/v0.20.1/crates/bevy_render/src/color_operations.wesl#L54-L67)では範囲を制限しない。CPU では [sRGB の 8 ビット化](https://github.com/bevyengine/bevy/blob/v0.20.1/crates/bevy_color/src/srgba.rs#L363-L392)で各成分を制限する。 |
| Unity | Shader Graph の [Sample Gradient](https://github.com/Unity-Technologies/Graphics/blob/master/Packages/com.unity.shadergraph/Editor/Data/Nodes/Input/Gradient/SampleGradientNode.cs#L63-L96) は区間内の補間係数を制限する。[OKLab から線形 RGB への変換](https://github.com/Unity-Technologies/Graphics/blob/master/Packages/com.unity.shadergraph/ShaderGraphLibrary/Functions.hlsl#L69-L83)では範囲を制限しない。CPU の `Gradient.Evaluate` の色域処理は未確認。 |

SwiftUI は [Gradient の `.perceptual`](https://developer.apple.com/documentation/swiftui/gradient/colorspace/perceptual) と
[`Color.mix`](https://developer.apple.com/documentation/swiftui/color/mix%28with%3Aby%3Ain%3A%29) で補間空間を指定できる。
公開仕様は知覚的な補間とだけ定め、[`Color.Resolved`](https://developer.apple.com/documentation/swiftui/color/resolved) は拡張線形 sRGB で値を持つ。
たとえば不透明な sRGB の純緑と純青を OKLab で補間した中点は、線形 sRGB では R ≈ −0.082 だが、線形 Display P3 では
約 (0.004, 0.384, 0.501) と色域に収まる。補間中に sRGB に制限すると、広色域の出力先で表示できる色も失われる。
