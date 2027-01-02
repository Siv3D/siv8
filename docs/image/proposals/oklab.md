# OKLab を使った配色の編集案

未採用。対象リリースは未定。[OKLab の値型と sRGB 変換](../../../Siv3D/include/Siv3D/OKLab.hpp)と
[図形の塗りでの OKLab 補間](../../renderer2d/patterns.md#multi-stop-gradients)は利用できる。
ここでは明度や色相を優先する色域変換と、配色を編集するための型や操作を検討する。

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
