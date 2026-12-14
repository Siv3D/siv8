# Physics2D

[公開 API](../../Siv3D/include/Siv3D/Physics2D.hpp) と [Box2D を使う実装](../../Siv3D/src/Siv3D/Physics2D)を変更するときは、作業に応じて次の資料を参照する。

| 作業 | 確認先 |
|---|---|
| 物体の寿命、固定更新、通知、検索、描画の変更 | [設計と関連テスト](design.md) |
| 更新頻度や精度の比較、負荷の測定、配布前の確認 | [性能と配布検証](performance.md) |
| Box2D の更新 | [同梱版の変更点とビルド設定](../development/third-party.md#box2d)、[上流の挙動と再検証条件](box2d-behavior.md) |
| v0.6 のサンプルの移植 | [単位の換算、更新ループ、材質、衝突処理の変更点](../../app-dev/guides/physics2d-v06.md) |

アプリを作るときは [Physics2D の使い方](../../app-dev/guides/physics2d.md)と[移動床、すり抜け、振り子、ドラッグの操作例](../../Test/Manual/Physics2D.md)を参照する。
