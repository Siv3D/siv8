# Texture processing extensions and backend research

**状態: `RenderTextureOps` の初期 5 操作（`Copy`, `Resample`, `Downsample`, `GaussianBlur`, `DualKawaseBlur`）は実装済み。本文書は未採用の拡張候補・代替バックエンド調査・設計判断の根拠を保持する（追加リリースの時期・範囲は未定）。**

採用済み仕様は [RenderTextureOps ガイド](../render-texture-ops.md) と
[RenderTextureOps.hpp](../../../Siv3D/include/Siv3D/RenderTextureOps.hpp)、保留課題は
[TODO.md](../../../TODO.md#rendertexture--depthtexture) を参照。

## 他エンジン・ネイティブ機能の比較から採用した前提

- **転送・単パス変換・多段フィルタの分離**: Unity (`CopyTexture` vs. `Blit`)・URP・Godot・bgfx・Filament と同様、無変換転送 (`Copy`)、単パス補間/形式変換 (`Resample`)、段階縮小 (`Downsample`)、汎用 `GaussianBlur`、近似広域ぼかし (`DualKawaseBlur` / 将来の `Bloom`) は契約を分ける（`GaussianBlur` を大半径で暗黙に縮小近似へ切り替えない；Bloom 向け RGB 縮小の alpha 規則を汎用 RGBA 処理へ流用しない）。
- **ネイティブ API の境界**:
  - D3D11 `CopySubresourceRegion` / Metal blit copy は同サイズ・同形式の mip 0 転送専用（全 mip 対象の `CopyResource` や、source 下位 mip を書き換える `generateMips`、空間縮小でない MSAA `resolve` と混同しない）。
  - **MPS (`MPSImageGaussianBlur` / `LanczosScale`) と Direct2D Gaussian**: 独自近似・打ち切り・境界規則や in-place fallback のテクスチャ差し替えを伴うため、共通 HLSL/MSL の離散 Gaussian 契約の代替にはしない。

## Compute 経路を初期実装から外した根拠（Metal 予備計測）

単独診断ツール [texture-processing-metal-bench.mm](../../../tools/benchmarks/texture-processing-metal-bench.mm)
で、1920x1080 `RGBA16Float` 上の native copy / 2-pass raster bilinear Gaussian / 2-pass Compute / shared-memory 融合 Compute (`8x8`, `8x32`) / MPS を比較した結果から得た判断:

```sh
xcrun clang++ -std=c++20 -O3 -DNDEBUG -fobjc-arc -Wall -Wextra -Werror \
  -framework Foundation -framework Metal -framework MetalPerformanceShaders \
  tools/benchmarks/texture-processing-metal-bench.mm -o /tmp/siv8-tp-bench
/tmp/siv8-tp-bench 1920 1080 4 1.6 8 13   # width height radius sigma iterations samples
/tmp/siv8-tp-bench 1920 1080 12 4 8 13
MTL_DEBUG_LAYER=1 /tmp/siv8-tp-bench 64 48 4 1.6 1 3
```

1. **dispatch 削減だけでは速くならない**: Apple M2 (1080p) で 2-pass raster (`R=4`: ~`0.56` ms, `R=12`: ~`0.89` ms) に対し、2-pass Compute (~`0.72` / `0.96` ms) や小タイル融合 Compute (`8x8`, `R=12`: ~`12.2` ms)、一時 UAV から通常 RT への書き戻し付き `8x32` Compute (~`0.98` / `1.85` ms)、MPS (~`0.72` / `1.0` ms) はいずれも GPU 時間で優位にならなかった（256x256 小画像や CPU encode 時間では Compute が短い場合もあるが、面積閾値での自動切替を正当化する差ではない）。
2. **`ShaderWrite` / UAV 付与のコスト**: 同じ 2-pass raster でも出力 RT に `MTLTextureUsageShaderWrite` を付けるだけで `0.556 -> 0.710` ms へ悪化した。全 `RenderTexture` への一律 UAV/ShaderWrite 付与は行わない。
3. **Compute 再検討の条件**: ①小画像での pass 準備費用の支配、②多段処理の単一 dispatch 融合（FidelityFX Blur 型 ring buffer や SPD 型多段 mip 生成・histogram/min-max reduction）で最終コピー込みの利益が実証された場合に限る。その際も SM5/MSL の group shared memory を基本とし、[D3D11Misc.cpp](../../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Renderer/D3D11/Device/D3D11Misc.cpp) の software driver (`FL10_1`) fallback を考慮する。

## 効果の提供形

今後の効果追加では、**①個別描画用シェーダ** と **②`source -> destination RT` 操作** の責務を明確に分ける（`ToScene` 専用関数は作らない）:

| 提供形 | 適する用途 | 状態と制約 |
| --- | --- | --- |
| エンジン提供 `PixelShader` + `ScopedCustomShader2D` (+ `ScopedPSConstantBuffer2D`) | 個別 sprite / アイコンの色調整（`Grayscale`, `Saturation`, `ColorMatrix` 等）や領域内 UV 効果 | 既存 target・変換・blend を維持し中間 RT 不要。ただし overdraw や定数切替で batch は分割される |
| `RenderTextureOps` (`source -> dst RT`) | 合成済み画像への処理、結果の再利用、resize、多段 blur、`Bloom`、余白を伴う `Outline`/`Shadow` | 明示した RT 解像度で描画状態を隔離して実行、`Workspace` を再利用 |

個別描画用シェーダを設計する際の必須契約:

- **対象描画の限定**: `Renderer2DDrawSubmission.hpp` では custom PS 有効時に図形・模様・破線の標準 PS が選ばれず、`CFont.cpp` の MSDF 文字も専用距離復元を持つため、テクスチャ用 PS が全 2D 描画へ自動適用される前提にしない。また `ScopedCustomShader2D` の入れ子は効果の重ね掛けではなく**置換**になる。
- **パラメータと補助 texture**: `PixelShader` 自体に可変状態を持たせず、定数型 + `ScopedPSConstantBuffer2D`（構築時スナップショット）を使う。`ApplyMask` / `Dissolve` / `ColorLookup` / `Displacement` は現在 `Graphics2D` に公開されていない**補助 texture slot の設定・復元 API** が前提になる。
- **着色順序・atlas UV・外周余白**: ①素材の色加工後に頂点色を掛けるか描画色全体に掛けるか（grayscale 素材への赤着色可否が変わる）、②`TextureRegion` の親 atlas UV 境界 clamp と単位（source texel / 描画座標 / 実画素）、③透明 sprite で RGB を別位置から引く際の PMA 整合、④PS 単体では描画形状の外側へ `Outline`/`Shadow`/`Glow` を広げられない点を仕様に含める。

### 濃度から配色を選ぶ GradientMap の評価

粒子の重なりを一つの輪郭にする場合と、地形の標高やヒートマップを色分けする場合で、
同じ処理を共有できるか調べる。基準画像は [CPU の Colorize](../../../Siv3D/include/Siv3D/ImageMask.hpp) で作れる。
GPU 側は既存の[カスタム PS と定数バッファ](../../../Test/Manual/ScopedCustomShader2D.md)で次のように試せる。

- 白い `SoftDot` をゼロクリアした `R16_Float` に加算描画する。濃度には R を使う。
  `BlendState::Additive` は描画先のアルファを保持する。色を付けるのは合算後の 1 回でよい。
- `ColorGradient` を等間隔にサンプリングした乗算済み RGBA 256 色を定数バッファに用意し、
  PS で濃度を 0～1 に制限して隣接色を補間する。濃度 0 を透明にすれば、そのまま背景に重ねられる。
  濃度画像を保持すれば、色替えのたびに粒子を描き直す必要も、CPU へ読み戻す必要もない。
- 同じ濃度で滑らかな配色と細い輪郭線を比べる。等間隔の表は狭い色の区間を落とし得る。
  半透明の境界では補間とアルファ乗算の順序、密集部では 1 を超える値をどこで丸めるかも確認する。
  配色の準備、描画ごとの定数転送とバッチ分割を含めて、標準提供の利点を判断する。

## 操作の候補と重要度

`S`: 基盤（実装済み）、`A`: 標準提供の優先候補（全件を同時採用する前提ではない）、`B`: 用途確認後に追加、`C`: 保留またはサンプル向け。

| 分類 | 重要度別の候補と設計上の注意 |
| --- | --- |
| **基盤・準備** | **S** (実装済み): `Copy`, `Resample`, `Downsample`, `GaussianBlur` / **A** (実装済み): `DualKawaseBlur` / **A**: custom PS `Blit` / **B**: `GaussianBlurH/V`, `ExtractChannel`/`ExtractAlpha`, `PackChannels`/`Swizzle`, `PremultiplyAlpha`/`UnpremultiplyAlpha` |
| **色調整**（個別描画 PS 優先） | **A**: `Grayscale`（`ColorF::grayscale()` の `0.299/0.587/0.114` と linear 輝度の選択を明示）, `Saturation`, `Brightness`/`Contrast`/`Exposure`, `ColorMatrix`（affine 色変換の合成基盤；中間 RT 丸めを挟む複数パスとの差を明示） / **B**: `Sepia`, `Invert`, `HueShift`, `Gamma`/`Levels`/`Curves`, `Duotone`/`GradientMap`, `ColorLookup`, `ReplaceColor`, `ToneMap` / **C**: 色温度・色管理全般（単純乗算・加算だけなら既存の [ScopedColorMul2D / Add2D](../color-scopes.md) で十分） |
| **マスク・合成** | **A**: `ApplyMask`, `Threshold`/`LuminanceToAlpha`, `CrossFade`（2 回の Source Over とは異なる PMA 重み混合）, `Composite`（2 入力明示と dst blend を区別）, `Dissolve` / **B**: `Dilate`/`Erode`, `Accumulate`/`Afterimage`（履歴 RT は呼び出し側所有） / **C**: `ChromaKey` |
| **輪郭・ぼかし** | **A**: `Outline`（alpha 輪郭；明暗変化の `EdgeDetect` と区別し余白契約を定義）, `Shadow`/`Glow`, `Bloom`（閾値・HDR・明示 pyramid 解像度を設計し暗黙拡大しない） / **B**: `Sharpen`, `EdgeDetect`, `DirectionalBlur`/`ZoomBlur`, 小上限 `Convolution` / **C**: `Emboss`・絵画調 |
| **色ずれ・変形** | **A**: `RGBShift`（一定 offset）, `ChromaticAberration`（中心距離依存の簡易 3-sample；透明領域の PMA 整合を定義）, `Displacement` / **B**: `Wave`/`Ripple`/`Swirl`, `LensDistortion` / **C**: レンズフレア |
| **画風・その他** | **A**: `Pixelate`（代表点 sample とブロック平均モザイクを区別） / **B**: `Posterize`, `OrderedDither`（誤差拡散と区別）, `Vignette`, `FilmGrain`/`Noise`（seed/時間を引数化）, `Scanlines` / **C**: `CRT`/`VHS`/`Glitch` 複合演出、および深度・速度・履歴・全体集計を要する `DoF` / `MotionBlur` / `TAA` / `SSAO` / `FFT` / 自動露出 |
