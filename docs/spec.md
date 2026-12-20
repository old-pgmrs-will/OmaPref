# OmaPref 設計・仕様

版 1.0.0。対象は Omarchy 4.5。画面の文言は日本語を基準に書く。

この文書は、OmaPref が何を読み、何を書き、どこで止まるかを決めた仕様である。操作手順は [manual.md](manual.md) にある。Omarchy 側の設定の調べ物は [omarchy-settings-spec.md](omarchy-settings-spec.md) にある。

## 1. 目的

OmaPref は Omarchy 4.5 のデスクトップ設定を、画面か `omapref` コマンドから変える。利用者が設定ファイルを手で編集しなくて済むようにする。

Wayland のアプリ ID は `omapref`。ウィンドウタイトルは OmaPref。デスクトップ項目の `StartupWMClass` も `omapref` である。

## 2. この版の範囲

この版が書くのは、`omarchy` コマンドで届く設定と、次のものだけである。

- `~/.config/omarchy/shell.json` の `idle.screensaver` と `idle.lock`
- `~/.config/omarchy/defaults/agent`
- `~/.config/omarchy/plugins/omapref.display-off/`（画面オフ用のユーザープラグイン。OmaPref が `manifest.json` と `Service.qml` を書く）と `~/.config/omarchy/omapref/display-off.json`（その秒数）
- `/etc/systemd/logind.conf.d/90-ai-server.conf` と `/etc/systemd/sleep.conf.d/90-ai-server.conf`（浮かぶ端末の `sudo` が書く）

この版が書かないものは次のとおりである。

- モニターの配置と解像度
- ポインター速度とキーリピート
- 角の半径や隙間の数値
- ナイトライトのスケジュール
- バーのウィジェット順
- `/usr/share/omarchy/` 以下のすべて
- `/etc/locale.conf` のシステムのロケール

パスワードは OmaPref が受け取らない。管理者パスワードが要る操作は、浮かぶ端末に渡す。

## 3. 構成

一つのバイナリ `omapref` である。C++ が判断とコマンド実行を持ち、QML が配置だけを持つ。ビルドは `qmake6` と `make`。見た目は Material Dark。

| 部分 | 役割 |
| --- | --- |
| `src/main.cpp` | 引数なしと `open` はウィンドウ。それ以外は画面を出さずコマンド |
| `src/cli.cpp` | `status`、`set`、`skill install` |
| `src/settings.cpp` | 値の検査と、実行するコマンドの計画。ファイルもプロセスも触らない |
| `src/backend.cpp` | 読み取り、実行、書き戻しの確認、元に戻す履歴 |
| `src/*.qml` | 7 ページの画面 |
| `src/theme.cpp` | アクセント色と角の丸みを、動いているテーマから取る |
| `src/translator.cpp` | `~/.config/omarchy/language` に合わせて文言を替える |

論理は C++ に置く。QML はスイッチの `onClicked` と、選択欄の `onActivated` だけで書き込む。再読み込みで画面が更新されても、同じ値を書き戻さない。

## 4. 設定の層

OmaPref は Omarchy の層をそのまま使う。

| 層 | 場所 | OmaPref の扱い |
| --- | --- | --- |
| 配布物 | `/usr/share/omarchy/`（`$OMARCHY_PATH`） | 読まない。上書きしない |
| ユーザー設定 | `~/.config/omarchy/` と `~/.config/hypr/` | アイドルとエージェントのファイルだけ、決まった手順で書く |
| 実行時 | `~/.local/state/omarchy/` | タッチパッドとタッチスクリーンの無効化ファイルの有無を読む |
| システム | `/etc` | `omarchy` コマンドに任せ、OmaPref は直接書かない。電源の二つのファイルだけは、浮かぶ端末の `sudo` が書く |

`shell.json` は深いマージをしない。ユーザーのファイルがあるときは、それが設定の全体である。アイドルの保存は、読んだ JSON の `idle.screensaver` と `idle.lock` だけを替え、ほかのキーを残して書き戻す。ユーザーのファイルが無い、または空のときは、配布物の `config/omarchy/shell.json` を読み、結果はユーザーのファイルに書く。配布物のファイルは変えない。

書き込みは一時ファイルへ出し、`rename` で置き換える。書き込んだあとは、その項目だけでなく設定全体を読み直す。画面と `omapref set --json` が見せる値は、読み直した値である。

## 5. 画面

初期サイズは幅 1100、高さ 760。最小は幅 860、高さ 520。左に 7 ページ、右にその内容がある。

| キー | ページ ID | 画面の名前 |
| --- | --- | --- |
| `1` | `appearance` | 外観 |
| `2` | `display` | ディスプレイ |
| `3` | `input` | 入力 |
| `4` | `idle` | アイドル |
| `5` | `apps` | アプリ |
| `6` | `system` | システム |
| `7` | `power` | 電源 |

上部に OmaPref のバージョン（`v1.0.0`）と Omarchy のバージョン（`Omarchy 4.6.1-1` の形）、処理中の表示、再読み込みがある。エラーは赤い帯、通知は暗い帯に出す。

処理中は別の変更を受け付けない。メッセージは「変更を適用しています。」である。

Omarchy のバージョンが 4.5 系でないとき、ページは表示したまま操作を止める。判定は `omarchy version` の出力が `^4\.5(?:\.|$)` に合うことである。`4.5`、`4.5.0`、`4.5.0-3` は対象である。`omarchy` が無いときは「omarchy が見つかりません。」とし、同じく書き込まない。

## 6. 読み取り

起動直後と、再読み込みと、書き込みのあとで、同じ手順を通す。主な対応は次のとおりである。

| 画面の値 | 読み方 |
| --- | --- |
| テーマ、背景、フォント、CJK | `omarchy theme`、`omarchy font` |
| 文字サイズ | `omarchy display text size` |
| バーの位置、背景、時計、電池パーセント | `omarchy bar` |
| バーの表示 | `omarchy toggle enabled bar-off`。終了コードが 0 のとき非表示 |
| 隙間 | `omarchy hyprland toggle enabled window-no-gaps`。フラグが無いときオン |
| 角、透過、配置 | `omarchy hyprland` |
| ドック | `omarchy dock` |
| 倍率 | `omarchy hyprland monitor scaling` |
| モニター一覧 | `hyprctl monitors -j` |
| ナイトライト | `omarchy toggle nightlight --status` の `enabled` |
| 起動したまま | `omarchy toggle idle status` の `enabled`。真のときアイドルを止めている |
| スクリーンセーバー | `omarchy toggle enabled screensaver-off`。フラグが無いときオン |
| アイドル秒数 | `~/.config/omarchy/shell.json` の `idle`。無ければ配布物の既定 |
| キーボード配列 | `hyprctl -j getoption input:kb_layout` |
| コンソールのキーマップ、X11 の配列、システムのロケール | `localectl status` |
| タッチパッド、タッチスクリーン | `omarchy-hw-touchpad` または `omarchy-hw-touchscreen` が機器を返したときだけ表示。無効化ファイルがあればオフ |
| 既定のターミナル、ブラウザー、エディター、エージェント、音声入力 | `omarchy default` |
| 言語 | `omarchy language` と `omarchy language list` |
| セッションのロケール | `omarchy language locale` |
| DNS | `omarchy dns` |
| 電源プロファイル | `omarchy powerprofiles list --active-state` |
| 自動スリープ、休止状態 | `/etc/systemd/logind.conf.d/90-ai-server.conf` と `/etc/systemd/sleep.conf.d/90-ai-server.conf` の有無。ファイルがあるときオフ |
| スリープのきっかけ | `busctl get-property org.freedesktop.login1 /org/freedesktop/login1 org.freedesktop.login1.Manager IdleAction HandleSuspendKey HandleLidSwitch` |
| システムが許可する操作 | 同じ相手への `busctl call` の `CanSuspend`、`CanHibernate`、`CanPowerOff` |
| Bluetooth | `bluetoothctl list` に Controller があるときだけ表示。電源は `omarchy bluetooth power is-on` |
| 通知の消音 | `omarchy-shell notifications isDnd` |
| クラッシュ通知 | `omarchy toggle enabled crash-capture-off`。フラグが無いときオン |
| メニューのサスペンド | `omarchy toggle enabled suspend-off`。フラグが無いときオン |
| 全画面デスクトップ | バー非表示のフラグと、隙間なしのフラグが両方あるときオン |

テーマ一覧、フォント一覧、言語一覧は、そのとき `omarchy` が返した項目を選択欄にする。固定の選択肢は画面側の表に持つ。現在の値が一覧に無いときは、その値を先頭に足して見せる。

## 7. 書き込みの原則

`src/settings.cpp` の `planApply` が、識別子と値と、直前に読んだ現在値から計画を作る。Backend がその計画を実行する。

計画の種類は次の四つである。

| 種類 | 動作 |
| --- | --- |
| コマンド | `omarchy` を待ち、終了コード 0 を成功とする |
| 切り離し | `omarchy-launch-floating-terminal-with-presentation` を切り離して起動する。成功時の通知は「端末のウィンドウで確認してください。」 |
| エージェントファイル | `~/.config/omarchy/defaults/agent` に名前と改行を書く。エージェントは起動しない |
| 何もしない | トグル専用の項目で、現在値と指定値が同じとき |

失敗したコマンドは設定を変えたことにしない。元に戻す履歴にも残さない。

次の四つは、現在値が `on` か `off` と分かっているときだけ、一度だけトグルする。不明なら「現在の値が不明です。再読み込みしてから、もう一度試してください。」で止まる。

- ナイトライト
- 通知の消音
- クラッシュ通知
- メニューのサスペンド

反転して渡すフラグは次のとおりである。画面のオンは、フラグを外す側である。

| 画面 | オンのとき渡すもの |
| --- | --- |
| バーを表示 | `omarchy toggle bar off` |
| 隙間 | `omarchy hyprland toggle window-no-gaps off` |
| アニメーション | `omarchy toggle animations on` |
| スクリーンセーバー | `omarchy toggle screensaver-off off` |

## 8. 設定一覧

値はコマンドに渡す文字列である。画面の日本語は、その値のラベルである。

### 外観

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| テーマ | `theme` | 印字できる 80 文字以内。先頭が `-` でなく、`/` を含まない | `omarchy theme set`。待ち 120 秒 |
| 背景の次へ | `background.next` | `open` | `omarchy theme bg next`。待ち 60 秒 |
| フォント | `font` | 印字できる 80 文字以内。先頭が `-` でない | `omarchy font set`。待ち 120 秒 |
| CJK の字形 | `cjk` | `default`、`jp`、`kr`、`sc`、`tc`、`hk` | `omarchy font cjk` |
| 文字サイズ | `textSize` | 整数 9 から 20 | `omarchy display text size`。待ち 120 秒。シェル、GTK、ターミナルは一緒に変わる |
| バーの位置 | `barPosition` | `top`、`bottom`、`left`、`right` | `omarchy bar position` |
| バーの背景 | `barBackground` | `opaque`、`glassy`、`none` | `omarchy bar background` |
| バーを表示 | `barVisible` | `on`、`off` | 上の反転表 |
| 時計 | `clockFormat` | 下の書式、または印字できる 80 文字以内 | `omarchy bar set omarchy.clock format` |
| 縦の時計 | `clockVertical` | 空でなく 80 文字以内。改行は残す。NUL は拒否 | `omarchy bar set omarchy.clock verticalFormat` |
| 電池のパーセント | `batteryPercent` | `on`、`off` | `omarchy bar set omarchy.power showPercentage true` または `false` に `--json` |
| 隙間 | `gaps` | `on`、`off` | 上の反転表 |
| 角 | `corners` | `theme`、`sharp`、`rounded` | `omarchy hyprland corners` |
| 透過 | `transparency` | `opaque`、`transparent`、`glassy` | `omarchy hyprland window transparency`。待ち 120 秒 |
| ウィンドウが 1 つのとき正方形 | `singleRatio` | `on`、`off` | `omarchy hyprland toggle single-window-aspect-ratio` |
| アニメーション | `animations` | `on`、`off` | 上の反転表 |
| ワークスペースの配置 | `layout` | `dwindle`、`scrolling`、`floating` | `omarchy hyprland workspace layout default` |
| ドックの位置 | `dockPosition` | `top`、`bottom`、`left`、`right` | `omarchy dock position` |
| ドックを自動的に隠す | `dockAutohide` | `on`、`off` | `omarchy dock autohide` |
| ピン留め | `dock.pin` | `^[A-Za-z0-9._+-]{1,200}$` | `omarchy dock pin` |
| ピンを外す | `dock.unpin` | 同じ形式 | `omarchy dock unpin` |

時計の組み込み書式は次のとおりである。

| 画面の例 | `clockFormat` |
| --- | --- |
| 日曜日 14:30 | `dddd HH:mm` |
| 日曜日 2:30 PM | `dddd h:mm AP` |
| 日曜日 14:30:05 | `dddd HH:mm:ss` |
| 日曜日 2:30:05 PM | `dddd h:mm:ss AP` |
| 14:30 | `HH:mm` |
| 2:30 PM | `h:mm AP` |
| 日 5月3日 14:30 | `ddd d MMM HH:mm` |
| 日 5月3日 2:30 PM | `ddd d MMM h:mm AP` |
| 5月3日 W18 2026 | `d MMMM 'W'ww yyyy` |
| 2026-05-03 14:30 | `yyyy-MM-dd HH:mm` |

縦の時計の組み込み書式は、改行を含む `HH\n—\nmm`、`h\n—\nmm\nAP`、`dd\nMMM\n'W'ww\n''yy`、`HH\nmm` である。

### ディスプレイ

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| フォーカス中のモニターの倍率 | `scale` | 0.5 以上 4 以下。`1`、`1.25`、`1.6`、`2`、`3`、`4`、または `0.5` から `0.999…` と `1` から `4` の小数 | `omarchy hyprland monitor scaling` |
| ナイトライト | `nightlight` | `on`、`off` | 現在値が分かっているとき `omarchy toggle nightlight` |
| モニター | `monitors` | 表示のみ | なし |

### 入力

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| キーボード配列 | `kbLayout` | 表示のみ | なし |
| コンソールのキーマップ | `consoleKeymap` | 表示のみ | なし |
| X11 の配列 | `x11Layout` | 表示のみ | なし |
| キーボード配列を選ぶ | `setup.keyboard` | `open` | 端末で `omarchy setup keyboard` |
| 入力メソッドを選ぶ | `setup.input` | `open` | 端末で `omarchy setup input` |
| タッチパッド | `touchpad` | `on`、`off` | `omarchy toggle touchpad`。機器があるときだけ表示 |
| タッチスクリーン | `touchscreen` | `on`、`off` | `omarchy toggle touchscreen`。機器があるときだけ表示 |

`~/.config/hypr/input.lua` が `kb_layout` を持っていると、Omarchy のキーボード設定は個人の指定を優先して戻る。この版の OmaPref は、その Lua を生成しない。

### アイドル

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| スクリーンセーバーとロックの秒数 | `idle` | スクリーンセーバーは 1 以上の整数。ロックは 0 または 1 以上の整数で、0 のときロックしない。ロックが 1 以上のときはスクリーンセーバー以上。画面の入力上限は 86400 | `shell.json` を書き、`omarchy-shell shell reloadConfig` |
| 起動したまま | `stayAwake` | `on`、`off` | オンは `omarchy toggle idle stay-awake`。オフは `omarchy toggle idle allow-idle` |
| スクリーンセーバー | `screensaver` | `on`、`off` | 上の反転表 |
| 画面オフ（秒） | `displayOff` | 0 から 86400 の整数。0 で使わない | 下の「画面オフ」 |

スクリーンセーバーが 0 以下、またはロックが負なら「スクリーンセーバーは 0 秒より大きくしてください。ロックは 0（なし）以上にしてください。」ロックが 1 以上で、スクリーンセーバーより短ければ「ロックはスクリーンセーバー以上の時間にしてください。」JSON でなければ「シェルの設定が正しい JSON ではありません。」ファイルを書けてもバーの再読み込みが失敗したときは、保存済みとして通知する。

ロックを 0 にすると、Omarchy はロックだけを無効にし、スクリーンセーバーは動かす（`IdleModel.js` の「0 はその動作を無効にする」）。「起動したまま」はアイドル監視ごと止めるので、スクリーンセーバーだけを残したいときはロック 0 を使う。ロックしないので、席を離れた画面は誰でも操作できる。

#### 画面オフ

Omarchy 4.5 と 4.6 のアイドル監視には、画面だけを消す動作が無い。スクリーンセーバーかロックが動いたときに限って画面が消える。そこで OmaPref は、シェルのサービスプラグイン `omapref.display-off` を `~/.config/omarchy/plugins/omapref.display-off/` に置く。

| ファイル | 内容 |
| --- | --- |
| `plugins/omapref.display-off/manifest.json`、`Service.qml` | OmaPref に同梱の内容。`displayOff` を適用するたびに上書きする |
| `omapref/display-off.json` | `{"seconds": N}`。プラグインが監視し、書き換えは再起動なしで効く |

秒数をプラグインのフォルダーに置かないのは、シェルがプラグインのファイルが変わるたびに全プラグインを読み直すためである。OmaPref は、同梱の内容と同じファイルを書き直さない。

プラグインは Quickshell の `IdleMonitor` で `seconds` 秒のアイドルを待つ。アイドルになったら `omarchy-shell idle status` の `enabled` が真のときだけ `omarchy-brightness-display off` を実行する。「起動したまま」の間と、アプリがアイドルを止めている間は、画面を消さない。入力があれば `omarchy-brightness-display on` を実行する。スクリーンセーバーもロックも始めない。

0 より大きい値を適用すると、OmaPref は `omarchy-shell shell rescanPlugins` のあと `omarchy plugin enable omapref.display-off` を実行する。0 のときは `display-off.json` を 0 にするだけで、プラグインは有効のまま何もしない。有効化に失敗したときは、保存済みとして通知する。

画面オフだけで運用するには、スクリーンセーバーをオフ（`screensaver-off` のフラグを置く）にし、ロックを 0 にする。

画面で秒数を編集したまま終了すると、「適用していないアイドル時間を破棄しますか。」と聞く。適用ボタンを押すまでファイルは変えない。文字入力中は、文字キーのショートカットを止める。

### アプリ

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| ターミナル | `terminal` | `alacritty`、`foot`、`ghostty`、`kitty` | `omarchy default terminal` |
| ブラウザー | `browser` | `chromium`、`chrome`、`brave`、`brave-origin`、`edge`、`firefox`、`zen` | `omarchy default browser` |
| エディター | `editor` | `code`、`cursor`、`zed`、`sublime_text`、`helix`、`vim`、`emacs`、`nvim` | `omarchy default editor` |
| エージェント | `agent` | 下の名前 | `~/.config/omarchy/defaults/agent`。起動しない |
| 音声入力 | `dictation` | 画面は `superwhisper` と `voxtype`。コマンドは `^[a-z0-9][a-z0-9-]{0,40}$` | 端末で `omarchy default dictation`。設定ファイルは OmaPref が書かない |

エージェントの名前は `pi`、`omp`、`opencode`、`ori`、`claude`、`codex`、`grok`、`openclaw`、`agy`、`hermes`、`copilot`、`crush`、`cursor-agent`、`muse`、`kimi`、`qwen`、`dsh`、`mcode`、`kiro-cli`、`freebuff`、`kilo`、`devin`、`amp`、`commandcode` である。

`omarchy default agent` は、未導入なら導入してからエージェントを起動する。OmaPref はそのコマンドを設定の保存に使わない。元に戻すとき、以前の値が空ならエージェントのファイルを消す。

### システム

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| 言語 | `language` | `^[a-z]{2,3}(-[A-Za-z]{2})?$` | `omarchy language`。待ち 60 秒 |
| セッションのロケール | `sessionLocale` | 表示のみ | なし |
| システムのロケール | `systemLocale` | 表示のみ | なし |
| DNS | `dns` | `Cloudflare`、`Google`、`DHCP` | 端末で `omarchy dns` |
| カスタム DNS | `dns.custom` | `open` | 端末で `omarchy dns Custom` |
| Bluetooth | `bluetooth` | `on`、`off` | `omarchy bluetooth power`。コントローラーがあるときだけ表示 |
| 通知を消音 | `notifications` | `on`、`off` | 現在値が分かっているとき `omarchy toggle notification silencing` |
| クラッシュ通知 | `crashCapture` | `on`、`off` | 現在値が分かっているとき `omarchy toggle crash capture` |
| 全画面デスクトップ | `fullscreen` | `on`、`off` | 確認のあと `omarchy toggle fullscreen desktop` |

電源プロファイルとメニューのサスペンドは、電源ページへ移した。

言語を変えると、Omarchy が言語ファイルとセッションの `LANG` を書く。システムのロケールは英語のままにする、というのが Omarchy のインストール仕様である。OmaPref はそれを画面に出すだけで、`/etc/locale.conf` は変えない。

一覧に無い値は「一覧にある値を選んでください。」不明な識別子は「不明な設定です。」である。

### 電源

| 画面 | 識別子 | 受け付ける値 | 実行 |
| --- | --- | --- | --- |
| 電源プロファイル | `power` | `power-saver`、`balanced`、`performance` | `omarchy powerprofiles set autodetect` |
| メニューのサスペンド | `suspendMenu` | `on`、`off` | 現在値が分かっているとき `omarchy toggle suspend` |
| 自動スリープ | `autoSleep` | `on`、`off` | 確認のあと端末で実行。オフは logind のファイルを書き、オンは消す。どちらも `systemctl reload systemd-logind` |
| 休止状態 | `hibernation` | `on`、`off` | 確認のあと端末で実行。オフは sleep.conf のファイルを書き、オンは消す |
| スリープのきっかけ | `sleepTriggers` | 表示のみ | なし |
| システムが許可する操作 | `sleepAbilities` | 表示のみ | なし |

自動スリープをオフにするファイルの中身は次のとおりである。アイドル、サスペンドキー、休止キー、蓋、ドック時の蓋を、すべて無視させる。

```
# AI server: never sleep or power off on its own.
[Login]
IdleAction=ignore
HandleSuspendKey=ignore
HandleHibernateKey=ignore
HandleLidSwitch=ignore
HandleLidSwitchDocked=ignore
```

休止状態をオフにするファイルの中身は次のとおりである。手動のサスペンドは許可したままにする。

```
# AI server: allow manual suspend only; no hibernation of any kind.
[Sleep]
AllowSuspend=yes
AllowHibernation=no
AllowSuspendThenHibernate=no
AllowHybridSleep=no
```

端末へ渡す文字列は `src/settings.cpp` の定数だけで作る。利用者の入力は入らない。ファイルの各行は一重引用符で囲むので、行に引用符を含めない。logind は `restart` するとデスクトップのセッションが終わるため、`reload` だけを使う。sleep.conf はスリープのたびに読まれるので、再読み込みは要らない。

ファイル名は `omarchy-sleep-disabled.conf` にしない。Omarchy はその名前を「スリープを全部止めた」と読み、メニューからサスペンドを隠す。移行処理で消すこともある。

この二つは、パスワードの要らない `sudo` があっても、他のプロセスが `systemctl suspend` や `poweroff` を呼ぶことは止めない。止めるのは OS が自分で始める操作だけである。

## 9. 元に戻す

成功したコマンド、エージェントの保存、アイドルの適用は、最大 50 件まで戻せる。新しい変更をすると、やり直す側の履歴は捨てる。

ピン留めの取り消しは、逆の `dock.unpin` または `dock.pin` である。

端末へ渡した操作（DNS、カスタム DNS、キーボード、入力メソッド、音声入力、自動スリープ、休止状態）は履歴に残さない。処理中は戻しもやり直しも受け付けない。

## 10. コマンド

引数が無いときと `omapref open` はウィンドウを開く。`status` と `set` は `QT_QPA_PLATFORM=offscreen` で動き、コンポジターにウィンドウを出さない。

```
omapref open
omapref status [--json]
omapref set <id> <value> [--json]
omapref set idle <screensaver-seconds> <lock-seconds> [--json]
omapref skill install [--json]
omapref help
omapref --version
```

`--json` はどの位置でも指定できる。`status` と `set` は成功で 0、失敗で 1 を返す。`status` は `omarchy version` が取れなければ 1 である。`help` と `--help` は使い方を出して 0 を返す。`--version` は単独で指定したときだけ、`OmaPref v1.0.0` の形で版を出して 0 を返す。

`status --json` は `version`、`supported`、`error`、`notice`、`values`、`present` を出す。`present` は `bluetooth`、`touchpad`、`touchscreen` の有無である。

`set --json` は `ok`、`error`、`notice` と、読み直した値を出す。アイドルのときは `idleScreensaver` と `idleLock`、それ以外は `id` と `value` である。JSON を付けない失敗は標準エラーへ、通知は標準出力へ出す。

`omapref skill install` は、同梱の説明を `~/.agents/skills/omapref/SKILL.md` へ一時ファイル経由で置く。

ブランド名（OmaPref、Omarchy、製品名、エージェント名）は翻訳しない。文言の原文は英語で、`src/i18n/ja.json` と `src/i18n/da.json` が対訳を持つ。`en.json` は空で、英語はソースの文字列そのものである。言語ファイルの 1 行目が言語コードで、読めないときは英語にする。

## 11. 見た目

アクセント色は、現在のテーマの `colors.toml` から取る。取れないときは `#FFD60A`。角の丸みは `hyprctl` の `decoration:rounding` から取る。テーマの切り替えでファイルやシンボリックリンクが替わっても、監視を掛け直して追従する。

表示言語は `~/.config/omarchy/language` を監視し、変わったら画面の文言を読み直す。

## 12. インストール

ソースはこのリポジトリである。置く場所は決めない。スクリプトは自分の位置からリポジトリの根を求める。成果物のバイナリはリポジトリに入れず、`bin/build` で作る。配備するときはコピーし、`build/omapref` へのシンボリックリンクにはしない。`bin/build` がビルドディレクトリを作り直すためである。

### このユーザー

`bin/install-user` がビルドしてから、次の 4 ファイルを置く。`XDG_DATA_HOME` の既定は `~/.local/share`、`XDG_STATE_HOME` の既定は `~/.local/state` である。

| 中身 | 場所 |
| --- | --- |
| バイナリ（755） | `~/.local/bin/omapref` |
| ランチャー | `$XDG_DATA_HOME/applications/omapref.desktop` |
| アイコン | `$XDG_DATA_HOME/icons/hicolor/scalable/apps/omapref.svg` |
| ライセンス | `$XDG_DATA_HOME/licenses/omapref/LICENSE` |
| 記録 | `$XDG_STATE_HOME/omapref/install.manifest` |

記録の 1 行目は `omapref-install 1`。続く行は `sha256`、空白二つ、絶対パスである。記録は一時ファイルへ書いてから置き換える。置いたあとに `update-desktop-database` があれば、ユーザーの applications ディレクトリに対して実行する。

`HOME` が空、または `/` のときは拒否する。`XDG_DATA_HOME`、`XDG_STATE_HOME`、`~/.local/bin` を実パスにした結果がホームの外なら拒否する。置き場所の祖先にシンボリックリンクがあるときも、解決して追う前に拒否する。置き場所自身がシンボリックリンク、または通常ファイルでないときも拒否する。ホームディレクトリそのものがシンボリックリンクであることは許す。

このマシンでは `~/.local/bin` が `PATH` の `/usr/bin` より後ろにある。後からシステムのパッケージを入れると、`/usr/bin/omapref` が優先される。

### アンインストール

`bin/uninstall-user` は、記録にある 4 パスだけを対象にする。判定を終えるまで削除しない。

| 状態 | 動作 | 終了コード |
| --- | --- | --- |
| 記録が無く、ファイルも無い | 「このユーザーには入っていません」 | 0 |
| 記録が無く、ファイルがある | 消さず残す | 2 |
| 通常ファイルで、記録の sha256 と一致 | そのファイルを削除 | 全部そうなら 0 |
| ファイルが無い | すでに無いものとして記録から外す | ほかが全部片付くなら 0 |
| シンボリックリンク | リンクもリンク先も残す | 2 |
| 中身が変わっている | 残す | 2 |
| ディレクトリ、記録の外、壊れた検査値、未知の版、重複、祖先がシンボリックリンク | 何も消さずに止まる | 1 |

全部消えたときは記録を消し、空なら `state/omapref`、`licenses/omapref`、`licenses` だけを `rmdir` する。`bin`、`applications`、`icons`、`hicolor` は消さない。`rm -rf` も、プロセスの停止もしない。一部を残したときは、残したパスだけを同じ形式で記録し直す。

検査コマンドが失敗したときは、中身が変わったものとしては扱わない。削除の前に止まる。

### システムパッケージ

`bin/install` は `pkgbuild` で `makepkg -fsi` を実行する。パッケージ版は 1.0.0。依存は `qt6-base`、`qt6-declarative`、`qt6-wayland`、`jq`、`omarchy`。入る場所は `/usr/bin/omapref`、`/usr/share/applications/omapref.desktop`、`/usr/share/icons/hicolor/scalable/apps/omapref.svg`、`/usr/share/licenses/omapref/LICENSE` である。この手順は管理者パスワードを求める。

デスクトップ項目は `Exec=omapref`、`Icon=omapref`、`Categories=Settings;` である。ユーザー向けインストールも同じファイルを使う。

## 13. テスト

`bin/test` は画面なしの単体テストである。Runner と一時的なパスを注入し、実機の言語や設定を変えない。

`bin/test-user-install` は一時的なホームで、インストールとアンインストールの拒否を試す。実ホームの OmaPref ファイルの有無は、開始時と終了時で同じであることを確認する。

`bin/shot` は README の画像を、サンプルの値と既定のアクセントで作り直す。撮影用の環境変数は `OMAPREF_GRAB`、`OMAPREF_FIXTURE`、`OMAPREF_LANGUAGE_FILE`、`OMAPREF_THEME_DIR`、`OMAPREF_PAGE`、`OMAPREF_CATALOG_DIR`、`OMAPREF_WIDTH`、`OMAPREF_HEIGHT` である。幅や高さが 0 のときは 1100×760 を使う。
