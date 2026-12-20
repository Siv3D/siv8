# ゲームの英数字見本を再生成する

[標準書体の比較](../../../app-dev/guides/game-fonts.md) と [外部書体のカタログ](../../../app-dev/guides/game-fonts/catalog.md) の PNG を、現在のチェックアウトの Siv3D で描き直します。
標準書体は `Typeface` を使います。外部書体は検証用のキャッシュから読み込み、ゲームやリポジトリには同梱しません。

## 描画結果を確認する

リポジトリのルートで実行します。Python 3.9 以降、初回取得に `curl`、描画には [単独作例の実行環境](../../../app-dev/README.md#単独作例をビルドして実行) とウィンドウを開ける環境が必要です。
Apple Silicon の macOS では Xcode と Metal Toolchain を用意してサンドボックス外で実行します。Windows x64 では Visual Studio の x64 開発者シェルで `python3` を `python` に読み替えます。

```sh
python3 tools/preview/game-fonts/generate.py --check
```

初回は外部素材を取得・検証します。[generate.py](generate.py) は [app-dev/run.py](../../../app-dev/run.py) に [Main.cpp](Main.cpp) を渡し、エンジンの差分ビルドを行います。
標準書体の `bundled.png` を先頭に、1 フレームにつき 1 枚をキャプチャします。

- `--check` は掲載中の PNG とバイト単位で一致すれば終了コード 0 です。差があればファイル名を表示し、全画像を一時フォルダに残して終了コード 1 を返します。ガイドの画像は変更しません。
- 引数なしなら常に一時フォルダに生成します。`--output PATH` では指定したフォルダの同名 PNG を上書きします。出力先は `Images` に表示されます。
- 描画環境や PNG エンコーダーの違いでも差が出ます。変更のあった行を原寸で開き、数字の内側、時刻の区切り、回復量の `+`、輪郭と影の欠けを確認します。

意図した差分を確認できたら、同じ素材を使ってガイドを更新します。

```sh
python3 tools/preview/game-fonts/generate.py --offline --update
```

すべての描画と寸法の検査が成功した後、[ガイドの画像フォルダ](../../../app-dev/guides/game-fonts/) で内容が変わった PNG と不足している PNG だけを書き込みます。

## 外部素材の取得と検証

```sh
python3 tools/preview/game-fonts/generate.py --fetch-only
python3 tools/preview/game-fonts/generate.py --offline --check
```

- [fonts.json](fonts.json) に配布元のコミットを固定した URL と SHA-256 を記録しています。`--fetch-only` は TTF と `OFL.txt` の不足分を取得して全件を検証し、ビルドせずに終了します。同じファミリーのライセンスは共有します。
- 取得済みのファイルも毎回検証します。`--offline` は不足があれば停止します。ハッシュが一致しない場合は表示されたファイルを確認し、新しい `--cache-dir PATH` で取得し直せます。
- キャッシュの既定値はシステムの一時フォルダ内の `siv8-game-fonts/` です。別の場所に残す場合は取得と描画の両方で同じ `--cache-dir PATH` を指定します。
- 確認後は不要な出力先と素材キャッシュを削除できます。描画用の一時フォルダは成功時に自動削除します。失敗時は `Output` に表示されたフォルダの `build.log` と `run.log` を確認できます。

## 書体を入れ替える

標準書体は `Main.cpp` の `LoadSheets()`、外部書体は `fonts.json` のシート名と配列順で見本が決まります。
標準書体を同じファイル名で更新すると、[エンジン](../../../Siv3D/src/Siv3D/EngineResource/CEngineResource.cpp) は展開済みの旧版を優先します。
`--cache-dir` が指定するのは外部書体の保存先です。標準書体の差し替え時は、旧版が展開されていない環境で新しい字形を確認してください。

外部書体を変更したら TTF とライセンスの原本を照合し、保存前のバイト列の SHA-256、配布元、書体名、必要に応じて可変フォントの `style` を更新します。
カタログの表も同じ行順で配布元・ライセンス・数字の送り幅・記号を確認します。行数や描画寸法を変える場合は `generate.py` の寸法検査も確認してください。
