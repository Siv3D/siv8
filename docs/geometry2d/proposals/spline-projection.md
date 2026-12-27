# 点から経路上の位置・接線・道のりを求める

**設計案・未実装。対象リリースは未定。** 初回の候補は、計測済みの経路に対する
1 点の射影とその結果型に絞る。

## 呼び出し例

車の位置 `pos` からコース上の進行距離 `progress` と進行方向の速度 `speedAlong` を求める。
経路を作ったときに [`Spline2DMeasure`](../../../Siv3D/include/Siv3D/Spline2DMeasure.hpp) を
`route` として準備し、各車の更新で使い回す。

現行の書き方では、検索が選んだ区間とパラメータを使って接線を求める。

```cpp
const auto& path = route.spline();
if (const auto hit = path.computeClosestPoint(pos))
{
	const auto [i, t] = hit->location;
	progress = route.distanceAt(hit->location);
	speedAlong = velocity.dot(path.segment(i).tangentAt(t));
}
```

提案する書き方では、同じ位置に対応する値をまとめて受け取る。

```cpp
if (const auto hit = route.project(pos))
{
	progress = hit->distanceAlong;
	speedAlong = velocity.dot(hit->tangent);
}
```

## 公開 API 案

```cpp
struct SplineProjection2D
{
	SplineLocation location;
	Vec2 point{ 0, 0 };
	double distanceSq = 0.0;
	Vec2 tangent{ 0, 0 };
	double distanceAlong = 0.0;
};

// Spline2DMeasure の public メンバー
[[nodiscard]]
Optional<SplineProjection2D> project(Vec2 point) const;
```

有限の座標を経路と同じ座標系で渡す。空の経路では `none` を返す。
それ以外では [`Spline2D::computeClosestPoint()`](../../../Siv3D/include/Siv3D/Spline2D.hpp)
と同じ `location`、最近点 `point`、入力点からの距離の二乗 `distanceSq` を返す。
`tangent` はその区間の `tangentAt(t)`、`distanceAlong` は経路の始点からの道のり
`distanceAt(location)`（座標と同じ単位の近似値）とする。結果は値で返し、経路を編集したら再検索する。

例えば `a = (0, 0)`、`b = (10, 0)` とする。`Bezier3::FromLine(a, b)` だけの経路に
点 `{ 3, 2 }` を射影すると、最近点は `{ 3, 0 }`、`distanceSq` は 4、`distanceAlong` は 3 になる。
同じ線分でも、`Bezier3{ a, a, a, b }` では `t = 0.5` での道のりは 1.25。
区間長に `t` を掛けるだけでは求められない。

### 位置が同じでも接線が違う場合

2 本の直線をつないだ次の経路では、B を表す `SplineLocation` が 2 つある。
どちらも道のりは 10 で、道のりだけから元の区間を復元することはできない。

```text
A (0, 0) ─────────→ B (10, 0)   { 0, 1 }  接線 →  project(B)
                    │           { 1, 0 }  接線 ↓  sampleAtDistance(10)
                    ↓
                    C (10, 20)
```

- 複数の区間で計算上の距離が等しければ、小さい区間番号を選ぶ。同一区間内の複数解も既存の最近点検索に従う。
  射影の接線は選んだ区間から直接求める。自己交差で前フレームと同じ枝を追跡する機能は含めない。
- 微分がゼロなら接線は `(0, 0)`。長さ 0 の区間も最近点の候補に含め、隣の区間から向きを借りない。
  全長 0 でも空でなければ位置を返し、道のりは 0 とする。
- 閉路の始点そのものを検索すれば、最初の区間の `t = 0` が選ばれ、道のりは 0 になる。
  最終区間の `t = 1` を直接 `distanceAt()` に渡すと全長を返す。射影に `DistanceMode` は設けず、
  周回用の `[0, 全長)` への変換は全長が正のときに呼び出し側で行う。

画面の右を +X、下を +Y とすると、単位接線に対して右を正とする横成分は
`hit->tangent.cross(pos - hit->point)`。端点の延長線上では横成分が 0 でも
最近点までの距離は正になり得る。符号付き距離は結果に含めず、接線がゼロのときの向きも用途側で決める。

## 既存 API との使い分けと採否

| 手元にあるもの | 式 | 主な用途 |
|---|---|---|
| 経路と点 | `path.computeClosestPoint(pos)` | 道路からの離れ具合を調べる。経路の計測は不要 |
| 計測済みの経路と最近点 | `route.distanceAt(hit->location)` | 検索済みの結果に道のりだけを補う |
| 計測済みの経路と点 | `route.project(pos)`（提案） | 進行距離と接線を同じ区間から得る |
| 計測済みの経路と道のり | `route.sampleAtDistance(d)` | 一定の速さで進む物体を配置する |

`computeClosestPoint()` を両クラスに持たせる案もある。ここでは、座標から経路上の進行距離へ写す
操作を `project()` と呼び、逆向きの `sampleAtDistance()` と対にする。
最近点が端点の場合もあり、常に垂線の足になるとは限らない。
既存の [`SplineClosestPoint2D`](../../../Siv3D/include/Siv3D/SplineClosestPoint2D.hpp) に
道のりを追加すると、長さを準備していない `Spline2D` の検索にも積分が必要になる。
2 つの結果型は共通の 3 項目の名前と順を揃え、射影結果からは `hit->point` のように直接読める形を選ぶ。

採否は[既存の経路テスト](../../../Test/Test_Spline2D.cpp)を基に、直線・曲線・折れ目・閉じ目・
自己交差・長さ 0・空の経路で現行の組み合わせと比較して判断する。特に折れ目では選んだ区間と接線を、
非等速な直線ではパラメータと道のりを区別して照合する。
繰り返し照会では経路の準備費を分け、現行の例を小関数にした場合と同じく
最近点検索 1 回、距離の逆引きなし、照会ごとの動的確保なしで済むことを確かめる。
