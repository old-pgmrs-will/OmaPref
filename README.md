# OmaPref

Omarchy 4.5 と 4.6 のデスクトップ設定を変えるアプリです。テーマ、バー、ドック、文字、既定のアプリ、言語、電源を、画面かコマンドから切り替えます。

![外観ページ。テーマ Solitude、背景 North Harbor、文字 Example Mono](images/omapref.png)

ランチャーの OmaPref から開きます。端末では `omapref` または `omapref open` です。設計と仕様は [docs/spec.md](docs/spec.md)、操作は [docs/manual.md](docs/manual.md) です。Omarchy 側の設定を調べた結果は [docs/omarchy-settings-spec.md](docs/omarchy-settings-spec.md) にあります。

## ショートカット

| キー | 動作 |
| --- | --- |
| `?`、`F1` | ショートカット一覧 |
| `Q`、`Ctrl+Q` | 終了。未適用のアイドル時間があるときは確認する |
| `R`、`Space` | 値を再読み込み |
| `Ctrl+Z` | 直前の変更を元に戻す |
| `Ctrl+Shift+Z` | やり直す |
| `1`–`7` | 外観、ディスプレイ、入力、アイドル、アプリ、システム、電源 |
| `Escape` | 確認、またはショートカット一覧を閉じる |

文字入力中は、文字キーのショートカットは動きません。

## コマンド

```
omapref status --json
omapref set <id> <value> --json
omapref set idle <screensaver-seconds> <lock-seconds> --json
omapref skill install
omapref --version
```

`status` と `set` は成功で 0、失敗で 1 を返します。`--json` の `set` は書き込んだあとに読み直した値を出します。エージェント向けの説明は `omapref skill install` で `~/.agents/skills/omapref/SKILL.md` に入ります。

## この版の範囲

第 1 段は `omarchy` コマンドで書く設定です。アイドル時間だけは `~/.config/omarchy/shell.json` の `idle.screensaver` と `idle.lock` を書き換え、ほかのキーはそのまま残します。

モニターの配置と解像度、ポインター速度とキーリピート、角や隙間の数値、ナイトライトのスケジュール、バーのウィジェット順は、この版では書きません。DNS、キーボード配列、入力メソッド、音声入力は端末を開きます。パスワードはアプリが受け取りません。Omarchy 4.5 と 4.6 以外では読み取り専用です。

## 開発を始める

必要なものは `qt6-base`（`qmake6`）、`qt6-declarative`、`qt6-wayland`、`gcc`、`make` です。実行ファイルはリポジトリに入っていません。ビルドで作り、配備します。

```
git clone <このリポジトリの URL> OmaPref
cd OmaPref
bin/test
bin/install-user
```

`bin/install-user` は `bin/build` でビルドしてから、`~/.local/bin/omapref` などに配備します。ビルドの成果物は `build/` にでき、Git には入りません。

## ビルド

```
bin/build
bin/test
bin/install-user
bin/uninstall-user
bin/test-user-install
bin/install
bin/uninstall
```

`bin/test` は画面なしで単体テストを実行します。`bin/install-user` はビルドしてから、このユーザーの `~/.local` にバイナリ、ランチャー、アイコン、ライセンスを入れます。`bin/uninstall-user` は、そのとき記録したファイルだけを消します。中身が変わったファイルとシンボリックリンクは残し、記録にないパスとディレクトリは消しません。`bin/test-user-install` は一時的なホームでその動作を試します。`bin/install` は `makepkg -fsi` でシステムのパッケージにします。`bin/uninstall` は、そのパッケージだけを `pacman -R omapref` で外します（確認あり、依存パッケージは消しません）。`bin/shot` は README の画像を、サンプルの値と既定のアクセントで作り直します。
