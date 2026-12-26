# Boost.Geometry への依存と削減の長期検討案

未採用の長期案。v0.8 系での全面撤去は目標にせず、実際の用途で負荷や保守コストが問題になった場合に再検討する。
公開 API のシグネチャは維持する。対象は Boost.Geometry に限り、他の Boost モジュールは残す。

## 依存が残る処理と再検討の判断材料

- [多角形の修復](../../../Siv3D/src/Siv3D/Polygon/GeometryCommon.cpp)と
  [集合演算](../../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_PolygonBoolean.cpp)では、入出力のコピー、演算中の作業領域、
  [Polygon の構築](../../../Siv3D/src/Siv3D/Polygon/PolygonDetail.cpp)を分けて測る。
  [出力輪郭の直接検証](../README.md#validation-of-generated-polygons)のように、確保が減っても処理時間の差が小さい場合がある。
- [折れ線](../README.md#closed-linestring-buffers)と[多角形](../../../Siv3D/src/Siv3D/Polygon/PolygonBuffer.cpp)の
  バッファ生成では、直接処理できる形状が実際の呼び出しに占める割合を確認する。
  [Triangle・Quad の枠描画](../../renderer2d/gpu-joins.md#direct-meshes)には既に直接生成する経路がある。
  [専用ベンチ](../../development/renderer2d-join-benchmark.md)で測った経路間の時間差は、
  現在も汎用処理に入る呼び出しに限って見積もりに使う。

実行時とビルド時の依存は分けて確認する。[多角形の検証](../README.md#validation-of-generated-polygons)、
[進捗バー](../rounded-drawing.md#progress-bar-fills)、
[離散 Fréchet 距離](../README.md#discrete-fréchet-distance)・[離散 Hausdorff 距離](../README.md#discrete-hausdorff-distance)
の計算は Boost.Geometry を呼ばない。[離散距離の実装](../../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_DiscreteDistance.cpp)は
単独でコンパイルでき、Boost.Geometry のヘッダを必要としない。集合演算と
[輪郭からの多角形構築](../../../Siv3D/src/Siv3D/Geometry2D/SivGeometry2D_ComposePolygons.cpp)は
それぞれ [GeometryCommon.hpp](../../../Siv3D/src/Siv3D/Polygon/GeometryCommon.hpp) を通じて依存する。
[三角形分割](../README.md#polygon-triangulation)のように処理を移す場合は、移動先を含めてコンパイル時間を比較する。

## 再検討する候補

- **対称差**　交差する三角形でも `sym_difference` の面積が `area(A) + area(B) - 2 * area(And(A, B))` と
  一致しないことがある。例えば `[(10,60), (-49,-19), (51,-42)]` と `[(31,127), (-41,-9), (76,11)]` の
  対称差は約 7,387.95。両方向の差を並べるだけでは、辺で接する領域に内部境界が残り、次の
  `Or(MultiPolygon, Polygon)` が失敗しうる。共有辺と交差の両方がある場合や、同一図形の処理時間も比較する。
- **集合演算とバッファ**　格子を使う場合は、座標の絶対値と図形どうしの寸法比を別々に変え、
  格子への変換範囲と復元後の頂点重複を確認する。交点の少ない密な輪郭の和集合、円や楕円の消滅直前までの縮小、
  拡大後の[頂点数上限](../../../Siv3D/include/Siv3D/Polygon.hpp)も評価する。
- **入力の借用**　[PolygonRingsView](../../../Siv3D/src/Siv3D/Geometry2D/PolygonGeometry.hpp) を参考に、
  読み取りだけの処理で外周・穴を借用する。書き換える修復処理には所有領域を用意する。
  穴の個数と総頂点数を独立に変えて調べ、削減できる確保と追加の型変換コードを比較する。
- **2 点の折れ線**　[Line](../../../Siv3D/src/Siv3D/Line/SivLine.cpp) と折れ線では先頭頂点と丸い線端の分割数が異なる。
  異なる 2 点でも極短の線では Miter の形状が変わる。例えば `(0, 0)` から `(1e-17, 0)`、距離 1 では
  折れ線が正方形、Line が細い長方形を返す。専用処理を検討する際は重複点、端点順、閉じ方と退化時の扱いも比較する。
- **三角形と凸四角形**　頂点列を読む利用者への影響を評価し、縮小で四角形が三角形になる境界を含める。
  [Quad](../../../Siv3D/include/Siv3D/Quad.hpp) の丸いバッファは距離 0 以下で文書と実際の結果に差があるため、
  共有ヘルパーを使う Triangle と Shape2D も調べ、挙動を決めてから置き換える。

## 汎用演算の撤去を判断する

残る呼び出し頻度、CPU 時間、[dissolve 拡張](../../../Siv3D/src/ThirdParty/boost/geometry/extensions/algorithms/dissolve.hpp)
の保守負担を基に、現行処理の隔離、自前の実装、代替ライブラリを比較する。
候補には double 精度の輪郭を渡し、ほぼ共線な辺、重複辺、頂点だけの接触、大きな座標移動を共通の入力で検証する。
既存の float ベースの描画用ライブラリをそのまま全面採用すると、小さな座標差が失われ得る。

一般化する場合は、交点と辺の分割、境界の再接続と穴の帰属、集合演算、修復と汎用バッファの順に検証する。
検証の失敗理由、同面積の場合の `CorrectOne`、`append` 失敗時の状態、字形の穴、JSON 復元、Loft、物理形状にも回帰試験を広げる。
全面撤去する場合はエンジン、[専用ベンチ](../../../tools/benchmarks/renderer2d-join-profile/profile.cpp)、両 OS のプロジェクト、
実ビルドの依存記録から Boost.Geometry と拡張への参照が消えたことを確認する。

## 各変更の検証

[ホスト別の手順](../../development/README.md#build-and-test) で対象テストを先に実行し、共有コード変更後はホストの全件を実行する。
macOS と Windows で回帰試験を照合し、描画に関わる変更では Metal と D3D11 で実画像も比較する。
性能は Release で変更前後の同一入力を反復し、時間と確保回数・累計要求バイト数を別々に測る。
図形生成の短縮とフレーム全体の差を分け、実測値を正否判定の閾値には使わない。
