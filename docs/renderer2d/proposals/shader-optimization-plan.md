# Built-in shader optimization assessment and plan

**状態: A2・A1・A4 は HLSL / MSL ソースおよび Windows 配布バイナリ（`.vs`/`.ps`）へ適用済みで両ホストの全自動回帰テストを通過。D3D11 の変更前後描画 A/B と両バックエンドの GPU 時間計測、および残る候補の採否判断を保留中（[TODO.md](../../../TODO.md#renderer2d--組み込みシェーダ最適化) で追跡）。**

公開 API・カスタムシェーダ契約・画質を変えない局所変更を先行し、状態管理や varying 契約、画質判断を伴う案は別段階で評価する。新たな最適化に着手する際は、事前に方針・変更箇所・期待結果を提示して承認を得る。

## 候補一覧と現在の判断

DXBC の approximate instruction `slots`（`vs_4_0` / `ps_4_0`, `OptimizationLevel3 | WarningsAreErrors`, `d3dcompiler_47.dll`）と Metal AIR（`metal -O3 -S -emit-llvm`）の命令削減は相互換算できず、最終 GPU 実行時間の改善率を直接意味しない。

| 状態 | 候補 | Metal AIR / D3D11 DXBC での変化と判断理由 |
| --- | --- | --- |
| **適用済み** | **A1**: Pattern の `ColorAdd` を PMA `mix` 後の 1 回へ集約 | 全 11 種で AIR `fmul`/`fadd` 各 `-1`、DXBC 各 `-1` slot（6 種で `dcl_temps` `3 -> 2`）。式の根拠は [Pattern の色合成](../patterns.md#color-composition) 参照 |
| **適用済み** | **A2**: Truchet の円弧距離を `sqrt` 前に二乗比較 | `abs(sqrt(min(dot(q,q), dot(q-1,q-1))) - 0.5f)` により scalar `sqrt` `3 -> 2`、DXBC `59 -> 57` slots（A1 併用で `56`）。根拠は [Truchet](../patterns.md#truchet) 参照 |
| **適用済み** | **A4**: 影なし MSDF (`MSDF_Init`) の除算集約 | 通常・Outline で vector `div` `2 -> 1`、DXBC `18 -> 17` / `20 -> 19` slots（`invTextureSize` を使う `Shadow`/`OutlineShadow`/`Print` は `2` 除算維持、`Glow` は対象外）。[MSDF font rendering](../msdf-font.md) 参照 |
| **D3D11 計測候補** | **B2**: Truchet 非 `Random` 配置での hash 回避 | Metal AIR は既に `switch` 分岐内だが、D3D11 `/O3` は全配置で hash を計算し `movc` 選択。まず `if (layout == 0u)` への `[branch]`（静的 `59 -> 61` slots、`if_z` ブロック化）の GPU 時間を 3 配置で測り、配置別専用 PS（`52 / 33 / 39` slots）のバイナリ増設が必要か判断する |
| **画質判断待ち** | **A3**: `PS_PatternTriangle` 4 サンプルの `Pattern_Skew` 線形分解 | `center ± offset1/2` 化で AIR `dot` `8 -> 6`、DXBC `34 -> 31` slots（temp `4 -> 3`）だが、後段 `frac`/`step` の境界サンプル反転で最大 `33/255` の色差を確認。アニメーション時のちらつき評価が先決 |
| **画質・効果待ち** | **M1**: `PS_PatternWeave` の `fwidth` 共有 | 既存 `fwidth(uv)` を `Pattern_CheckersFiltered(uv + 0.5, ...)` と共有し AIR `fwidth` `2 -> 1` になるが、`uv + 0.5` の丸め差で最大 `1/255` の差が出る |
| **負荷根拠待ち** | **B3**: Pattern 背景色 PMA の CPU 前計算 | PS で約 `3` slots 減（A1 の `-1` と一部重複）だが、`PatternParameters` と `ColorMul` 双方の状態追従が `flush()` で必要になり、[payload 契約](../patterns.md#parameter-payload) の生背景色を読む custom PS との互換確認も要る（Metal コンパイラは uniform 計算を前出しし得る） |
| **初期対象外** | **B4**: `Pattern_UVTransform` の VS 移動 | PS で `2–3` slots 減るが、[PatternParameters.hpp](../../../Siv3D/include/Siv3D/Pattern/PatternParameters.hpp) の「組み込み Pattern PS は `uv` に変換前描画座標を受け取る」公開 custom shader 契約を壊すため派生経路管理が過大 |
| **負荷根拠待ち** | **B5**: MSDF 逆アトラス寸法の定数化 | `GetDimensions` (`resinfo` + div；追加 sample ではない) 除去で DXBC `2–3` slots 減るが、`GlyphCacheManager::updateTexture` の `DynamicTexture` 再生成や複数フォント/絵文字 fallback への厳密な状態追従が必要 |

## バックエンド・起動時の独立検討項目

- **Windows 通常起動時の HLSL 再コンパイル解除**:
  [CEngineShader_D3D11.cpp](../../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/EngineShader/D3D11/CEngineShader_D3D11.cpp)
  の `init()` は現在 `#if 1` で全 30 エントリーポイントを起動時にソースから再コンパイル・保存している。単に `#if 0` にすると HLSL 更新時の配布バイナリ更新漏れを招くため、エントリーポイント一覧の一元化と明示的な再生成/検証手順を同時に整える。
- **Metal 固有候補**:
  - `VS_Shape` / `VS_Pattern` 頂点配列の `constant VSInput*` -> `const device VSInput*` は予備計測で有意差なし（定数バッファは変更しない）。
  - `half` 限定利用は画面転送の `texture2d<half>`・出力色から検討し、UV・位置・微分・MSDF 距離・Truchet hash 入力は `float` を維持する。
  - [MetalRenderPipelineState.mm](../../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Renderer/Metal/RenderPipelineState/MetalRenderPipelineState.mm) のキャッシュミス同期 PSO 生成は、まず頻出組み合わせの事前生成を計測し、不足時に Binary Archive を検討する。

## 混同しない別判断（非優先・仕様変更扱い）

- **PolkaDot の中心対称 quad 微分**: `length(repeat)` の微分は中心を囲む対称 `2x2` quad で `fw = 0` になり得るが、`length(fwidth(uv))` への置換は見え方を変えるため局所最適化には混ぜない（無根拠な epsilon も足さない）。
- **MSDF 強縮小時の下限**: `msdfgen` 参照実装の screen pixel range `>= 1` 下限は AA 方針の設計判断として別途画像比較する（`MSDF_PixelRange = 16` 自体は生成側と対の定数であり変更不可；通常/Outline の sample は既に 1 回、Shadow/Print は別 UV のため 2 回）。
- **既に最適化済みの箇所**: `Wave` の `sin`/`cos` は DXBC で既に単一 `sincos` 命令、`Pattern_Skew` の定数三角関数は定数畳み込み済み、基本 Shape/Texture PS（`2` / `4` slots）は mega-shader 化せず維持、全画面表示は既に 3 頂点 fullscreen triangle（sample 1 回）。

## 検証原則

1. 変更前後で描画面積・頂点数・draw call・blend・MSAA・sampler を固定し、大面積少数 quad と小面積多数 quad、状態固定と頻繁な状態切替、CPU 提出時間と GPU 時間（D3D11 timestamp disjoint 除外、VSync 待機除外）を分離して交互反復計測する（CPU 側の確認には [Renderer2DPipelineState.md](../../../Test/Manual/Renderer2DPipelineState.md) を併用）。
2. 丸め由来の `1/255` 差も自動許容せず、発生位置・透明合成・連続フレームでのちらつきを確認し、既存の厳密な hash・端点・状態復帰テストを緩めない。採用時は両ホストで全自動テストと Windows 配布バイナリ再生成（`fxc /dumpbin` 照合）を完了させる。
