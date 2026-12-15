# Boost.Geometry への依存を減らす実装計画

未採用の提案。v0.8 系の内部改善を候補とし、各変更の採用時期と全面撤去の時期は未定。
公開 API のシグネチャは維持する。対象は Boost.Geometry に限り、他の Boost モジュールは残す。

## 変更の順序

[閉じた折れ線の処理](../README.md#closed-linestring-buffers)と[離散 Fréchet 距離](../README.md#discrete-fréchet-distance)に続き、
離散 Hausdorff 距離、進捗バー、三角形分割は互いに独立して採否を決める。
一般の多角形演算を置き換える前に、これらの変更だけで得られる性能と保守性を評価する。
変換を減らす効果は、入出力のコピー、計算中の作業領域、返却する図形の構築に分けて測る。

## 独立して置き換えられる処理

| 変更単位 | 実装方針 | 採用の判断材料 |
| --- | --- | --- |
| [進捗バー](../../../Siv3D/src/Siv3D/SimpleGUI/SimpleProgressBar.cpp) | 既存の角丸矩形の輪郭を進捗位置の垂直線で切り、凸の結果を扇状に分割する。全幅では切断を省く | [SimpleProgressBar のテスト](../../../Test/Test_SimpleProgressBar.cpp) に加え、0、微小正、角の境目、全幅、細幅で形状と表示を確認する。即時型の毎回生成と保持型の変更時・キャッシュ利用時を分けて測る |
| [三角形分割の型分離](../../../Siv3D/src/Siv3D/Polygon/Triangulate.cpp) | Boost の穴配列を受ける境界を [ClosedLineString.cpp](../../../Siv3D/src/Siv3D/Polygon/ClosedLineString.cpp) 側に寄せる。Earcut は外周と穴の頂点を参照したまま使う | この翻訳単位の依存ヘッダから Boost.Geometry が消え、頂点の複製や確保が増えない。穴あり・なしと半透明の枠で被覆を比較する |

離散 Hausdorff 距離は別に評価する。[現在の API](../../../Siv3D/include/Siv3D/Geometry2D/Misc.hpp) は
最初の点列から次の点列への片方向の値を返す。x 座標がそれぞれ `{0,1}` と `{0,1,10}`、全て y=0 なら
順方向 0、逆方向 9 を維持する。一方が空なら正の無限大を返す。
枝刈りが効かない点列で低速化し得るため、二乗距離の全探索と早期終了版を比較する。対称化は別の仕様判断とする。

## 輪郭のコピーと小図形の汎用処理を減らす

- **出力の再検証**　[折れ線のバッファ出力](../../../Siv3D/src/Siv3D/Polygon/LineStringBuffer.cpp)と `Or(MultiPolygon, Polygon)` を調べる。
  末尾と重複点の扱いをそろえた上で、[GeometryCommon.cpp](../../../Siv3D/src/Siv3D/Polygon/GeometryCommon.cpp)
  の既存の輪郭用検証を直接呼び、成功時だけ再検証なしで所有型へ移す。検証失敗時の戻り値と成分の選別を保つ。
- **入力の借用**　[PolygonRingsView](../../../Siv3D/src/Siv3D/Geometry2D/PolygonGeometry.hpp) を参考に、
  読み取りだけの処理で外周・穴を借用する。書き換える修復処理には所有領域を用意する。
  穴の個数と総頂点数を独立に変えて調べ、削減できる確保と追加の型変換コードを比較する。
- **小図形**　異なる 2 点の折れ線から始め、三角形、凸四角形の順に対象を広げる。
  [Line](../../../Siv3D/src/Siv3D/Line/SivLine.cpp) と折れ線では先頭頂点と丸い線端の分割数が異なる。
  頂点列を読む利用者への影響を評価し、縮小で四角形が三角形になる境界を含める。
  [Quad](../../../Siv3D/include/Siv3D/Quad.hpp) の丸いバッファは距離 0 以下で文書と実際の結果に差があるため、
  共有ヘルパーを使う Triangle と Shape2D も調べ、挙動を決めてから置き換える。

## 汎用演算の撤去を判断する

残る呼び出し頻度、CPU 時間、[dissolve 拡張](../../../Siv3D/src/ThirdParty/boost/geometry/extensions/algorithms/dissolve.hpp)
の保守負担を基に、現行処理の隔離、自前の実装、代替ライブラリを比較する。
候補には double 精度の輪郭を渡し、ほぼ共線な辺、重複辺、頂点だけの接触、大きな座標移動を共通の入力で検証する。
既存の float ベースの描画用ライブラリをそのまま全面採用すると、小さな座標差が失われ得る。

一般化する場合は、交点と辺の分割、境界の再接続と穴の帰属、集合演算、修復と汎用バッファの順に検証する。
検証の失敗理由、同面積の場合の `CorrectOne`、`append` 失敗時の状態、字形の穴、JSON 復元、Loft、物理形状にも回帰試験を広げる。
最後にエンジン、[専用ベンチ](../../../tools/benchmarks/renderer2d-join-profile/profile.cpp)、両 OS のプロジェクト、
実ビルドの依存記録から Boost.Geometry と拡張への参照が消えたことを確認する。

## 各変更の検証

[ホスト別の手順](../../development/README.md#build-and-test) で対象テストを先に実行し、共有コード変更後はホストの全件を実行する。
macOS と Windows で回帰試験を照合し、描画に関わる変更では Metal と D3D11 で実画像も比較する。
性能は Release で変更前後の同一入力を反復し、時間と確保回数・累計要求バイト数を別々に測る。
図形生成の短縮とフレーム全体の差を分け、実測値を正否判定の閾値には使わない。
