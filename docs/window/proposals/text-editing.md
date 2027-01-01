# テキスト編集と入力欄の役割分担

**v0.8 向けの未採用案。** 最初の対象は横書きの単行プレーンテキスト。
[現行の TextInput](../../../Siv3D/include/Siv3D/TextInput.hpp) は維持する。
以下で「案」としたコードは呼び出し方の比較用。既存のヘッダーだけでは動かない。

## 使う側から比較する

| 作りたいもの | フレームごとの呼び出し | 呼び出し側で保持するもの |
| --- | --- | --- |
| 末尾入力で十分なチャット（現行） | `TextInput::UpdateText(text, TextInputMode::SingleLine)` | `String` |
| ゲーム独自の名前入力（案） | `TextInput::EditLine(name)` | `TextEditState`。描画方法は自由 |
| ラベルの選択とコピー（現行） | `placed.hitTest(point)` と `layout.selectedText(range)` | `TextLayout` と選択の両端 |
| 設定画面の入力欄（案） | `SimpleGUI::TextBox(name, pos, width)` | `TextBoxState`。入力開始や描画も部品に任せる |

### 確定した文字を受け取るだけなら現行のまま

```cpp
String text;
if (not TextInput::Start()) { return; }
const ScopeExit stop{ [] { TextInput::Stop(); } };
while (System::Update())
{
    TextInput::UpdateText(text, TextInputMode::SingleLine);
    font(text, TextInput::GetEditingText()).draw(40, 40);
}
```

`font` は作成済みの書体。確定本文だけを表示する場合は `font(text).draw(40, 40)` でよい。
既存の `cursor = TextInput::UpdateText(text, cursor)` も挿入位置を呼び出し側が決める用途に残す。
どちらにも矢印移動やクリップボードの読み取りを追加しない。ゲームが同じキーを別の操作に使える。

### 自作の名前入力で標準的なキー操作だけを使う案

```cpp
TextEditState name{ U"しろ" };
name.selectAll();
if (not TextInput::Start()) { return; }
const ScopeExit stop{ [] { TextInput::Stop(); } };

while (System::Update())
{
    const auto edit = TextInput::EditLine(name);
    if (edit.action == TextEditAction::Submit)
    {
        SaveName(name.text());
        break;
    }
    if (edit.action == TextEditAction::Cancel) { break; }

    const auto view = TextInput::GetEditView(name);
    font(view.text).draw(40, 40);
}
```

`SaveName` はアプリの処理。描画を省いても編集は進む。この最小例は文字だけを描く。
選択やキャレットを描きたいときは次の例に差し替える。ゲーム中の一時入力では
[チャット作例](../../../Test/Manual/TextInput.md) のように開始と停止を画面の遷移に合わせる。

### 同じ状態を使って自分で描く案

```cpp
// ループの外
TextLayout layout;
Array<RectF> highlights;

// EditLine(name) の後。表示する文字列が変わったときだけ再配置する。
const auto view = TextInput::GetEditView(name);
if (not layout || layout.text() != view.text) { layout = TextLayout{ font, view.text }; }
const auto placed = layout(Vec2{ 40, 40 });

placed.selectionRects(view.selection, highlights);
for (const auto& r : highlights) { r.draw(ColorF{ 0.2, 0.4, 0.8 }); }
placed.draw();
placed.selectionRects(view.composition, highlights);
for (const auto& r : highlights) { Line{ r.bl(), r.br() }.draw(2, Palette::Orange); }
if (const auto caret = placed.caretRect(view.caret, 2))
{
    caret->draw();
    TextInput::SetCaretRect(*caret);
}
```

ここでは固定の書体とシーン座標を使う。スクロールは配置原点に含め、描画と候補位置に同じ矩形を使う。
カメラやローカル変換を使った場合はシーン座標に戻して通知する。点滅で描画を休む間も位置は通知できる。
短い名前の例では文字列を比較している。常設の入力欄では本文、未確定文字、配置条件の変更を記録し、
キャレット移動やスクロールだけのフレームでは全文比較と再配置を省く。

変換中でなく、最新の配置と本文が対応していれば、クリックやドラッグで得た位置をそのまま使える。
`extend` は Shift を押したクリックまたはドラッグの継続。押下開始は枠内に限定する。
ポインターで選択を変えたら描画前にビューを取り直す。

```cpp
if (const auto hit = placed.hitTest(Cursor::PosF()))
{
    if (extend) { name.selectTo(hit->position); }
    else        { name.moveTo(hit->position); }
}
```

読み取り専用の文章なら [既存のドラッグ選択とコピー](../../../Test/Manual/TextSelection.md) だけで足りる。
編集セッションを開始せず、折り返しと明示改行を区別する `layout.selectedText(range)` を使う。

### SimpleGUI に操作と描画を任せる案

```cpp
TextBoxState name{ U"しろ" };
TextBoxState town{ U"札幌" };

while (System::Update())
{
    const auto a = SimpleGUI::TextBox(name, { 40, 40 }, 300);
    const auto b = SimpleGUI::TextBox(town, { 40, 96 }, 300);
    if (a.changed || b.changed) { RefreshPreview(name.text(), town.text()); }
    if (b.action == TextEditAction::Submit) { SaveProfile(name.text(), town.text()); }
}
```

`RefreshPreview` と `SaveProfile` はアプリの処理。フォーカスのある欄だけが入力を受ける。
この例では `TextInput::Start()` や `EditLine()` を別途呼ばない。
[CheckBox](../../../Siv3D/include/Siv3D/SimpleGUI.hpp) と同じく状態を第 1 引数に置く。
本文変更と送信を区別するため、戻り値は `EditLine` と共通にする。

## 状態と責務

| 担当 | 決めること |
| --- | --- |
| OS バックエンドと `TextInput` | 入力の有効化、IME による消費、確定文字とコマンドの順序、未確定文字、OS 標準の候補位置。新しい `EditLine` は入力列を 1 回だけ処理し、必要なときだけ Clipboard を呼ぶ |
| `TextEditState` | 確定本文、方向付き選択、書記素単位の移動と置換。フォントやウィンドウなしでも操作できる |
| [TextLayout](../../../Siv3D/include/Siv3D/TextLayout.hpp) | 原文位置と描画位置の変換、行情報、選択矩形。入力やフォーカスを変更しない |
| 自作 UI または SimpleGUI | 編集対象の決定、クリック、ドラッグ、フォーカス移動、スクロール、クリップ、点滅、表示と候補位置の通知 |
| アプリ | 送信、保存、文字数・内容の制約、入力欄を閉じる条件、取り消し時の下書きの扱い、ゲーム操作の抑制 |

- **編集状態**　`TextEditState` が `String` を所有し、初期カーソルは末尾。`text()` は確定本文の読み取り専用参照。`setText()` は全文を入れ替えて末尾に移動する。選択部分だけ変えるときは `replaceSelection(value)` を使う。可変参照を保持すると、外部更新で選択や書記素のキャッシュが壊れる。既存の `String` を直接更新する用途には現行 API がある。
- **選択**　`selection()` は `TextPosition anchor, focus` の組を返す。起点を保持し、`moveTo(pos)` は両端を移動、`selectTo(pos)` は可動端だけを移動する。`selectAll()` は先頭から末尾を選ぶ。`selection().range()` は UTF-32 要素単位の昇順の半開区間 `TextRange`。両端の index が等しければ affinity が違っても選択は空。引数が範囲外なら端に収め、書記素の途中なら直前の境界にそろえる。
- **結果**　`TextEditResult` の `changed` は確定本文が実際に変わる編集があったときだけ立つ。移動・選択・未確定の更新・コピーでは立たない。`action` は `None / Submit / Cancel / Next / Previous` のいずれか。本文変更と送信が同じフレームでも両方伝える。暗黙の bool 変換は設けない。`clipboardFailed` は要求した読み書きが失敗したときに立てる。
- **表示**　`GetEditView(state)` の戻り値は `TextEditView`。`text` は `const String&`、`caret` は `TextPosition`、`selection`、`composition`、`target` は表示文字列上の `TextRange`。入力先の欄で変換中のときだけ表示用バッファを使い、それ以外では確定本文をそのまま参照する。状態の変更、次の更新、入力先変更、停止を越えてビューを保存しない。本文と選択だけが必要な処理はビューを作らない。
- **GUI の状態**　`TextBoxState` は編集状態に加えて配置、スクロール量、ドラッグや点滅の状態を保持する。フォントやテーマを編集状態に抱え込ませない。[現行の SimpleGUI](../../../Siv3D/src/Siv3D/SimpleGUI/SivSimpleGUI.cpp) の一時要素が消えても状態を保てる。常設の部品を追加する場合もこの処理を共用する。

### 既存 API に機能を足すだけでは足りない理由

`String&` と `size_t` の組は挿入位置を渡すには十分だが、逆方向の選択や変換取消時の復元には起点も必要になる。
`UpdateText` に選択引数やフラグを追加する案では、クリップボードにアクセスする条件や
`TextInputMode::Default` の改行・タブと単行の送信・フォーカス移動の違いが呼び出しから見えにくい。
このため、標準のキー操作をまとめて選ぶ入口を `EditLine` として分ける。
左右移動を GUI ごとに実装する必要もなくなる。既存の更新と新しい編集は内部の挿入・削除処理を共有する。

## 入力順序と編集の規則

[現行のフレーム処理](../../../Siv3D/src/Siv3D/TextInput/SivTextInput.cpp) は確定文字と一部の制御文字、および最後の未確定状態を持つ。
`UpdateText` の後で `KeyLeft.down()` を見ると、同一フレームの「a → 左 → b」は本来の `ba` にならない。
また、変換を取り消したフレームの末尾では未確定文字が空になっている。`GetEditingText().isEmpty()` は Esc がアプリに届いた証明にならない。

1. ネイティブ側で IME が消費しなかった操作を確定文字列、移動、削除、選択、クリップボード操作、Enter、Esc、Tab に分け、受信順に蓄積する。修飾キーとリピートは操作時点の値を使う。文字列は連続部分をまとめ、コマンドをまたいで結合しない。変換の開始・更新・部分確定・終了も順序を失わないようにする。
2. [Windows](../../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/TextInput/CTextInput.cpp) では [PumpMessages](../../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Siv3DMainHelper.cpp) の `TranslateMessage` が生成する `WM_CHAR` より後の操作が、`WM_KEYDOWN` で先に処理されないかを検証する。キーと文字の二重処理、AltGr の誤判定にも注意する。[macOS](../../../Siv3D/src/ThirdParty/GLFW/cocoa_window.m) では `doCommandBySelector:` と Command ショートカットの経路を整理し、各操作を一度だけ渡す。どちらも IME が使った矢印・確定・取消を本文に再適用しない。
3. `GetRawInput()` は従来の確定文字と制御文字だけを返す。新しい操作を私用領域などの文字に符号化しない。`UpdateText` と `EditLine` は入力の消費権を共有する。停止中や適用済みのフレームで `EditLine` を呼んでも状態を変えず、結果は変更なし・操作なしとする。移動だけで生の文字列が空のフレームでも二重適用しない。未確定表示の取得と再描画は何度でもできる。
4. 未消費の Enter、Esc、Tab、Shift+Tab でそれぞれ Submit、Cancel、Next、Previous を返し、そこで処理を区切る。例として「A → Enter → B」では送信対象は A。同じ入力先を維持すれば B は次の更新に回し、停止・切り替えなら破棄する。Cancel 自体では確定本文を巻き戻さない。

繰り越しは `EditLine` 内で扱う。`GetRawInput()` は受信したフレームでだけ B を含み、次のフレームに重複して返さない。
`GetEditView` では処理済みの位置までの未確定状態を使う。送信後に始まった変換を送信前の本文に表示しない。
単行に収めるため、IME がまとめて確定した文字列に含まれる改行やタブも貼り付けと同じ規則で整形する。
送信とフォーカス移動は独立したキー操作からだけ起こす。

| 単行編集の操作 | 動作 |
| --- | --- |
| 左右 | 選択があればその方向の端で畳む。空なら 1 書記素進む。端では停止 |
| Shift + 左右 | 起点を残し、可動端を 1 書記素動かす。起点を越えて反転できる |
| 行頭・行末、Shift 併用 | 単行では本文の先頭・末尾。Windows の Home / End、macOS の行頭・行末コマンドに対応 |
| Backspace / Delete | 選択中は範囲を一度削除。空なら直前 / 直後の 1 書記素を削除 |
| 挿入・確定・貼り付け | 選択を置換し、挿入した内容の直後に畳む。空の確定通知だけでは選択を消さない |
| Ctrl / Command + A、C、X、V | 全選択、コピー、切り取り、貼り付け。長押しで切り取りや貼り付けを繰り返さない |

境界は [Unicode::GraphemeRanges](../../../Siv3D/include/Siv3D/TextBoundary.hpp) に合わせる。
結合濁点や ZWJ 絵文字の途中で分割しない。挿入・削除で左右が結合したときは次の操作の前に結合後の末尾へ移動する。
入力のないフレームで再分割せず、同じ本文の連続移動で計算済みの境界を再利用する。

## 選択中に変換を始めたら

例として「次は東京です」の「東京」を右から左へ選択する。起点 4、可動端 2、置換範囲は `[2, 4)`。
次の表の角括弧は変換中の範囲を示す。

| 操作 | 保存・送信の対象となる本文 | 画面表示 |
| --- | --- | --- |
| 選択直後 | 次は東京です | 次は**東京**です |
| 変換開始 | 次は東京です | 次は[しんおおさか]です |
| ここで取り消す場合 | 次は東京です | 次は**東京**です。選択方向も維持 |
| 取り消さず「新」を部分確定 | 次は新です | 次は新[おおさか]です |
| 残りを確定 | 次は新大阪です | 次は新大阪です |

- 変換開始時は置換範囲を表示上だけ未確定文字に差し替え、通常の選択ハイライトを隠す。最初の空でない確定でだけ元の選択を置換する。部分確定後の取り消しでは確定済みの部分を残す。
- `GetEditingSelection()` は未確定文字列内の相対位置。表示上の `target` は挿入位置を加えて求める。表示キャレットは対象の先頭を使い、書記素の途中なら直前の境界に合わせる。空範囲は位置として扱う。本文中の選択とは別に持つ。
- 初版では変換中の本文クリック・移動・貼り付けは IME を優先し、未確定のまま本文の選択を動かさない。表示上の添字を直接本文に書き戻さない。別の欄へ移るときは未確定分を取り消す。プログラムから全文を入れ替える場合も先に変換を終了させる。

## コピー、切り取り、貼り付け

[Clipboard::SetText](../../../Siv3D/include/Siv3D/Clipboard.hpp) は現在 `void`。
**変更方針は `bool Clipboard::SetText(StringView text)`**。OS にテキストを書き込めたときだけ true。
通常の呼び出しでは戻り値を無視できるようにする。関数ポインタの型は変わるため、利用側も再ビルドする。
[選択のコピー](../../../Test/Manual/TextSelection.md) と [パターンのコピー](../../../Test/Manual/PatternCollection.md) の成功表示を戻り値で制御する。

```cpp
// 変更後の切り取りの中核。編集対象は確定本文。
const auto range = name.selection().range();
if (range.begin != range.end)
{
    const StringView part = StringView{ name.text() }.substr(range.begin, range.end - range.begin);
    if (Clipboard::SetText(part)) { name.replaceSelection(U""); }
}
```

- 空選択のコピーと切り取りは何もしない。失敗時は本文と選択を保持する。コピー対象に未確定文字や自動折り返しを含めない。変換中の操作は先に IME に任せる。
- [内部インタフェース](../../../Siv3D/src/Siv3D/Clipboard/IClipboard.hpp) から結果を返す。[Windows](../../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Clipboard/CClipboard.cpp) は変換と領域確保をクリップボードの消去前に済ませ、開く・消去・登録の失敗を伝える。[macOS](../../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/Clipboard/CClipboard.mm) は変換失敗時の空文字への置換をやめ、書き込み結果を返す。埋め込み NUL などで全文を表せない入力は消去前に拒否する。OS 側で消去後に登録が失敗した場合、以前のクリップボード内容の復元までは保証しない。
- 貼り付け要求が来たときだけ `Clipboard::GetText()` または専用の再利用バッファで読み取る。取得先に編集中の本文を渡さない。失敗・空文字・整形後に空となる入力では選択を削除しない。単行では CRLF を 1 個、単独の CR、LF、タブ、行区切り、段落区切りをそれぞれ 1 個の空白にし、残る制御文字を除く。貼り付けた改行・Esc・Backspace が送信・取消・削除を起こさないよう、整形した文字列を一度だけ挿入する。
- 通常フレームにポーリングしない。ネイティブの入力キューをロックしたままクリップボードにアクセスしない。読み書きの失敗はテスト用の代替実装で再現し、自動テストで利用者のクリップボードを変更しない。

## 入力先と画面の管理

- 1 ウィンドウにつき同時に 1 つの入力先。自作 UI は現行の `Start` / `Stop` で明示的に管理し、別の欄に切り替えるときはいったん停止する。SimpleGUI は欄の識別子と入力開始ごとの世代で所有者を識別する。手動入力と GUI が互いの入力を開始・停止しないようにする。同じ所有者の再開始は現行どおり成功、別の所有者が使用中の開始・停止要求は失敗とする。OS スレッドに利用者の `String&` や一時 GUI 部品のアドレスを保持しない。
- GUI はフレーム開始時の所有者に入力を一度だけ渡す。クリックや Tab による次の所有者は全欄の更新を集めて決める。旧欄の確定入力を反映し、変換の残りを破棄してから新しい欄を開始する。切り替え時に届く古い通知を新しい欄へ流さない。欄が消えた場合も、無効化・非表示と同様に所有権を解放する。Base と Overlay で再適用しない。
- アプリ外へのフォーカス移動では [現在の方針](../text-input.md) に従い、下書きと入力先を保持し、未確定分を破棄する。ゲームは物理キーを引き続き取得できる。編集中と終了直後の押しっぱなしをゲーム操作に使うかはアプリが決める。
- 初版は横書き単行。複数行の上下移動と折り返し行の Home / End には最新の `TextLayout` が必要になる。縦移動では最初の希望 X を保ち、隣の行で `hitTest` する。自動折り返しの前行末と次行頭は `TextPosition::affinity` で区別する。同一フレーム内で挿入後に移動するなら、移動の前に再配置する。この処理は自作 UI と GUI で共用する配置依存の処理として検討する。

## 実装と採否の順序

1. 本文と選択の操作をフォントなしで検証する。逆方向の選択、端での移動、空選択、結合後の次の操作を扱う。既存の `UpdateText` と編集の基礎処理を共有し、単純な末尾追記で全文の分割を増やさない。
2. `SetText` の成否と受信順の入力列を整え、GUI なしの単行編集で試す。同一フレーム内の挿入・移動・貼り付け、切り取り失敗、変換取消と部分確定、従来 API との二重適用を確認する。
3. 自作欄と SimpleGUI の 2 欄を同じ条件で比べる。呼び出し順を入れ替えたフォーカス移動、欄の消失、スクロール後の候補位置、変換確定と送信の分離を両 OS で確認する。入力なし、選択のみ変更、長い貼り付けでコピー・確保・再配置の発生箇所も比べる。
4. 単語移動、複数行、Undo / Redo、再変換は後続。Undo の単位を考える際は部分確定を含む一連の変換を識別できるようにする。再変換には確定本文と選択を OS と同期できる仕組みが別途必要になる。
