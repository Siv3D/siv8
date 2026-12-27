# 2D 描画のカリング

描画先に対して固定した矩形を指定し、範囲に届かない描画の CPU 処理を省く。
[`Trail` と `TrailMotion`](../geometry2d/trail.md#区間カリングと再構築) は通常の `draw()` で区間を選ぶ。
自作の描画処理では [`Graphics2D::IsCulled()`](../../Siv3D/include/Siv3D/Graphics2D.hpp) で
メッシュの準備などをまとめて省ける。

```cpp
const ScopedCullingRect2D culling{ Scene::Rect() };
const auto transformer = camera.createTransformer();

track.draw(9, Palette::White);
motion.draw(16, Palette::Cyan);

if (not Graphics2D::IsCulled(localBounds))
{
    mesh.draw();
}
```

## 座標と判定

[`ScopedCullingRect2D`](../../Siv3D/include/Siv3D/ScopedCullingRect2D.hpp) に渡す矩形は
**現在のビューポート左上を原点とする論理描画座標**。高解像度の Scene 全体でも通常は
`Scene::Rect()` を指定する。[変換順](quad-warp.md)は Local → Camera → QuadWarp → 判定座標 →
シーン解像度変換 → ビューポートの画面変換。部分ビューポートではその論理寸法に合わせる。
`Graphics2D::GetDrawingSize()` はビューポートの設定を含まない。

- `IsCulled()` には描画変換前の座標で、線幅、接合、線端を含む範囲を渡す。
  幅と高さは非負とし、線や点も位置を持つ。描画時と同じ変換を設定してから判定する。
- `true` なら描画を省ける。境界に接する場合や判定できない場合は残す。
  `false` には範囲外のものも含まれる。更新や衝突判定をこの戻り値に依存させない。
- 範囲をまたぐ区間は丸ごと描く。画素の切り抜きにはピクセル座標の
  [ScopedScissorRect2D](../../Siv3D/include/Siv3D/ScopedScissorRect2D.hpp) を使う。
  後段のぼかしに必要な範囲は呼び出し側で広げる。未対応の描画処理には影響しない。

## 設定と復元

設定は [Renderer2D](../../Siv3D/src/Siv3D/Renderer2D/IRenderer2D.hpp) の CPU 側で持つ。
設定の変更だけでは GPU コマンドを積まず、バッチを分割しない。`Graphics2D::Flush()` をまたいで保持する。
`Graphics2D::GetCullingRect()` は判定の可否にかかわらず、設定中の `Optional<RectF>` を値で返す。

| 操作 | 動作 |
|---|---|
| 引数なし | 設定を変更しない |
| `ScopedCullingRect2D{ none }` | 無効。初期状態も同じ。`IsCulled()` は常に `false` |
| 幅または高さが 0 以下のカリング矩形 | 空範囲。常に `true` |
| 入れ子・ムーブ | 内側で置き換え、破棄時に復元。ムーブで復元の責任を移す |
| Local・Camera の変更 | 矩形を固定し、判定時の変換を使う |
| 非恒等の QuadWarp・カスタム頂点シェーダ | 設定を保持し、非空の範囲では判定を見送る |
| シザー変更 | カリング矩形に影響しない |
| `ScopedViewport2D`・[`ScopedRenderTarget2D`](render-texture.md) | 設定中は一時的に `none`。必要なら内側で指定し直す |

最後の規則は同じ描画先の再指定、Scene、複数描画先にも共通。既定構築や構築失敗では設定を変えない。
描画先の復元時に描画発行が失敗しても外側の設定を復元する。内部で一時的に描画先を変更する処理には適用しない。

## 判定の実装

[Culling2D](../../Siv3D/src/Siv3D/Renderer2D/Culling2D.hpp) は一度の描画で使う矩形・変換を取得する。
平行移動を比較先の四辺に織り込み、拡縮だけの場合は各軸を独立に比較する。
回転やせん断では各軸に射影した二つの区間の最小値同士、最大値同士を加える。
この方法は反転を扱え、外側の矩形を除外できれば内側の矩形も除外できる。

描画時には行列の合成と頂点シェーダで float の丸めがある。平行移動量、ビューポート寸法、
比較先の座標から余裕を取り、積が相殺する場合は各項の絶対値も考慮する。
例えばカメラ中心が x = 1200006.875、倍率が 10.1 のとき、理論上のカメラ範囲から外れた線が
画面端に残ることがある。[実画面の比較](../../Test/Test_Trail.cpp)では特定の GPU のずれ量を仮定せず、
カリングの有無で画像を比較する。[共通判定とバッチ](../../Test/Test_Graphics2DCulling.cpp)、
[Metal の描画先復元](../../Test/Test_MetalScopedRenderTarget2D.cpp)も参照。

同じ変換で大量に判定するときは矩形の逆変換と再利用も候補になる。
逆行列を安全に求められない場合は順変換を使うか判定を見送る。
方式により余分に残る描画は変わるため、変換方向や途中の矩形を公開契約に含めない。
