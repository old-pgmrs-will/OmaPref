# Omarchy 4.5 設定仕様

対象バージョンは `omarchy version` の **4.5.0-3**（2026-11-21 にこのマシンで確認）。パッケージパスは `$OMARCHY_PATH` = `/usr/share/omarchy`。

この文書は GUI 設定アプリの入力仕様です。メニュー（`Setup` / `Appearance`）が既に持っている項目のうち、設定ファイルを開かせているもの、と、ファイルにしか無い項目を、アプリが安全に読み書きできる形で固定します。

## 1. 設定は4層ある

| 層 | 場所 | GUI の扱い |
|---|---|---|
| パッケージ既定 | `/usr/share/omarchy/` | 読むだけ。更新で上書きされる |
| ユーザー設定 | `~/.config/` | 永続化の本体。ここだけを更新する |
| 実行時状態 | `~/.local/state/omarchy/` | トグル、適用済みテーマ、背景リンク。コマンドが書く |
| システム | `/etc/`、systemd | `omarchy` コマンド経由。パスワードが要るものは既存のセットアップを起動する |

ユーザーの Hyprland ファイルは、パッケージ既定を**読み込んだあと**に足されます。空に近いファイルは「全部デフォルト」という意味で、既定のコピーではありません。

```
~/.config/hypr/hyprland.lua
  dofile  bootstrap.lua
  require default.hypr.omarchy          # パッケージの bindings / input / looknfeel / windows
  require hypr.monitors|input|bindings|looknfeel|autostart
  require default.hypr.toggles          # 状態ディレクトリの lua を全部読む。最後に勝つ
```

だからトグル（隙間なし、アニメーションなし、角丸、不透明）は、`looknfeel.lua` に書いた値より後から適用されます。GUI が独自の lua を足すなら、`require("default.hypr.toggles")` **より前**に置きます。後ろに置くと、メニューのトグルが効かなくなります。

シェルは違います。`~/.config/omarchy/shell.json` が空でなければ、それが設定の全体です。パッケージの `config/omarchy/shell.json` とはディープマージしません（`omarchy-shell-config` の `source_file`）。ファイルが無いときだけパッケージ既定を読みます。

## 2. 書いてよい経路

GUI はファイルを文字列で組み立て直さない。既にあるコマンドを呼び、コマンドが無いキーだけを、そのファイルの所有範囲に限定して更新する。

| 経路 | いつ使う | 適用 |
|---|---|---|
| `omarchy <group> <action>` | コマンドがあるすべての項目 | コマンドが再読み込みまで行う |
| `omarchy bar` / `omarchy dock` | `shell.json` のバーとドック | jq で差分更新し、`mv` で原子的に書き、`omarchy-shell shell reloadConfig` |
| `shell.json` の `idle.*` だけ | アイドル秒数。専用コマンドは無い | 同じ原子的 jq。他のキーは残す |
| `~/.config/hypr/*.lua` の決まったキー | モニター、入力、隙間、角の数値。専用コマンドが無いもの | 保存後に `hyprctl reload` と `hyprctl configerrors` |
| `hyprsunset.conf` | 夜間ライトの時刻スケジュール | `omarchy restart hyprsunset` |
| 対話セットアップの起動 | キーボード一覧、入力メソッド、指紋、FIDO2、sshd、Git | `omarchy-launch-floating-terminal-with-presentation` |

`omarchy refresh …` はバックアップしたうえでファイルをパッケージ既定で上書きします。通常の保存には使いません。GUI に「初期化」を置くなら、対象名を表示して確認を取ります。

`/usr/share/omarchy/` へは書きません。テーマの色を変えるときは `~/.config/omarchy/themes/<slug>/` にオーバーレイを置き、`omarchy theme set <slug>` で適用します。

パスワードが要る操作（DNS、カーネル、Plymouth、ハイバネーション、ハイブリッド GPU、指紋、FIDO2、sshd）は、GUI が秘密を受け取らない。既存のターミナル付きセットアップを開きます。

## 3. 画面構成

Omarchy メニューの並びを、アプリのページに対応させます。

1. **外観** — テーマ、背景、フォント、文字サイズ、バー、ウィンドウ、ドック、ワークスペース、アニメーション
2. **ディスプレイ** — 解像度・配置・スケール、夜間ライト
3. **入力** — キーボード、タッチパッド、速度
4. **アイドル** — スクリーンセーバー、ロック、スリープしない
5. **既定のアプリ** — 端末、ブラウザ、エディタ、エージェント、音声入力
6. **システム** — 言語、DNS、電源プロファイル、Bluetooth、ハードウェアのオンオフ
7. **後回し** — キーバインド編集、ウィンドウルール、プラグインの中身、フック、セキュリティ手順、ブート画面

各コントロールは次を持ちます。

- 読み取りコマンド（表示の正）
- 書き込みコマンド、または所有するファイルとキー
- 適用方法
- 失敗したときにウィンドウへ出す文言（静かに無視しない）

## 4. 外観

### テーマと背景

| 項目 | 読み取り | 書き込み | 実体 |
|---|---|---|---|
| テーマ | `omarchy theme current` / `omarchy theme list` | `omarchy theme set <name>` | 名前は `~/.local/state/omarchy/current/theme.name`。展開結果は `current/theme/`。表示名とスラッグの両方が通る |
| 背景 | `omarchy theme bg current` | `omarchy theme bg set <path>` / `omarchy theme bg next` | `current/background` はシンボリックリンク |
| 追加の壁紙 | ディレクトリ一覧 | `~/.config/omarchy/backgrounds/<slug>/` に置く | テーマ適用後も残る |
| 背景イントロ | `omarchy theme bg intro status` | `omarchy theme bg intro enable\|disable` | |

テーマ適用はロック（`$XDG_RUNTIME_DIR/omarchy-theme-set.lock`）を取り、多くのアプリ配色を生成し直します。GUI は適用中に二重送信しない。

色の編集は別作業です。在庫テーマは `/usr/share/omarchy/themes/<slug>/`。変えるなら同じスラッグで `~/.config/omarchy/themes/<slug>/colors.toml` だけを置き、もう一度 `omarchy theme set` する。`colors.toml` から `alacritty.toml` や `shell.toml` などが生成されます。生成物を直接編集しても、次のテーマ適用で消えます。

このマシンのテーマは **Tokyo Night**。背景リンク先は `current/theme/backgrounds/1-winding-road.webp`。

### フォントと文字サイズ

| 項目 | コマンド | 範囲 |
|---|---|---|
| 等幅フォント | `omarchy font current` / `list` / `set <name>` | 端末設定と fontconfig をまとめて更新し、`font-set` フックが走る |
| CJK 字形 | `omarchy font cjk` | `jp\|kr\|sc\|tc\|hk\|default` |
| 文字サイズ | `omarchy display text size [9-20\|reset]` | 下記の3つを同時に動かす |

文字サイズの基準はシェル 12px = GTK `text-scaling-factor` 1.0 = 端末 9pt です。指定は整数 px で 9 から 20。書き込み先は次のとおりです。

- `~/.config/omarchy/shell.toml` の `[font] base-size`。テーマの `shell.toml` の上に重なり、テーマを替えても残る。シェルはファイルを監視する
- `gsettings` の `org.gnome.desktop.interface` `text-scaling-factor`
- 入っている端末のフォントサイズ（alacritty / kitty / ghostty / foot）

`shell.toml` の他のセクション（`bar`、`controls`、`menu` など）はテーマトークンです。GUI は `base-size` 以外を書きません。書くときも `omarchy display text size` に任せます。このコマンドは `[font]` 以外の行を残します。

このマシンはフォント **JetBrainsMono Nerd Font**、文字サイズ **10 px**（GTK 係数 0.8182、端末 8 pt）。

### バー

設定ファイルは `~/.config/omarchy/shell.json`（`version` は 1）。バーの操作はすべて `omarchy bar` に寄せます。このコマンドは jq の `NORMALIZE` を通してから原子的に書き、実行中のシェルを再読み込みします。部分的な JSON を自分で書き戻すと、書いていないウィジェットが消えます。

| キー | 値 | コマンド |
|---|---|---|
| `bar.position` | `top` `bottom` `left` `right`。無いときは top | `omarchy bar position` |
| `bar.background` | `opaque` `glassy` `none` | `omarchy bar background` |
| `bar.transparent` | 古いキー。`true` は `none`、それ以外は `opaque` と読む | 背景を書くとこのキーは削除される |
| `bar.layout.*` | `left` `centerBegin` `center` `centerEnd` `right`。任意で `tray` | `omarchy bar move` / `put` / `set` / `get` |

`center` はバー中央のまとまりです。時計の隣に置きたいウィジェットは `centerBegin` か `centerEnd` に入れます。`center` に足すと時計が中心からずれます。

`glassy` は Hyprland 側のフラグ `~/.local/state/omarchy/toggles/hypr/bar-glassy.lua` と対になります。`omarchy bar background` がそのコピーと削除を行います。GUI はフラグファイルを直接触りません。

ウィジェットの既知 id:

`omarchy.menu` `omarchy.workspaces` `omarchy.clock` `omarchy.media` `omarchy.indicators` `omarchy.system-update` `omarchy.tray` `omarchy.weather` `omarchy.microphone` `omarchy.audio` `omarchy.network` `omarchy.tailscale` `omarchy.agents` `omarchy.power` `omarchy.bluetooth` `omarchy.monitor`

時計の書式は `omarchy bar set omarchy.clock format <qt-format>` と `verticalFormat`。縦バーのときだけ `verticalFormat` を見せます。バッテリーパーセントは `omarchy bar get omarchy.power showPercentage` と `omarchy-shell omarchy.power togglePercentage`。

このマシンのバーは上、背景は不透明（ファイル上は古い `transparent: false`）。時計は `dddd HH:mm`。右端は tray、キーボード、agents、bluetooth、network、audio、monitor、power。`centerEnd` の `omarchy.elsewhen` に都市リストが入っています。`plugins` は `io.voxtype.settings` のみ。

バーの表示そのものは `omarchy toggle bar`。フラグ名は反転で、`bar-off` があると隠れます。

### ウィンドウ

実効値はファイルではなくコマンドの出力を見ます。テーマとトグルの両方が同じ項目を触るためです。

| 項目 | 読み取り | 書き込み | 状態ファイル |
|---|---|---|---|
| 隙間 | `omarchy hyprland toggle enabled window-no-gaps` | `omarchy hyprland window gaps toggle` | `toggles/hypr/window-no-gaps.lua` があるとき隙間なし |
| 角 | `omarchy hyprland corners` → `theme` `sharp` `rounded` | `omarchy hyprland corners <値>` | `corners-sharp.lua` または `corners-rounded.lua`。`theme` は両方を消す |
| 透明度 | `omarchy hyprland window transparency` → `opaque` `transparent` `glassy` | 同じコマンドに値 | `window-opaque.lua` / `window-glassy.lua`。どちらも無いとテーマ既定（このマシンは transparent） |
| 1ウィンドウ比率 | `omarchy hyprland toggle enabled single-window-aspect-ratio` | `omarchy hyprland window single square aspect toggle` | 有効時だけ lua がある |
| アニメーション | `omarchy hyprland toggle enabled no-animations` | `omarchy toggle animations` | フラグがあるとき**オフ**。ブラーと影も切る |
| 既定レイアウト | `omarchy hyprland workspace layout default` | 値は `dwindle` `scrolling` `floating` | ワークスペース個別の上書きは `workspace-layouts/` |

パッケージの見た目既定（`default/hypr/looknfeel.lua`）は、内側の隙間 5、外側 10、枠 2、レイアウト `dwindle`、角 0、影なし、ブラーなし、アニメーションあり。このマシンの `looknfeel.lua` はコメントだけなので、この既定にトグルが乗っています。角は `theme`、透明度は `transparent`、レイアウトは `dwindle`、アニメーションと隙間はオンです。

数値（隙間の px、角の半径）はコマンドがありません。第2段で `looknfeel.lua` に `hl.config` を書きます。トグルより前に読まれるので、「隙間なし」「アニメーションなし」はトグルが引き続き優先します。

### ドック

フローティングのワークスペースでだけ見えます。`omarchy dock` が `shell.json` の `dock` を更新します。

| キー | 値 | コマンド |
|---|---|---|
| `dock.position` | 四辺。無いときは bottom | `omarchy dock position` |
| `dock.autohide` | 真偽。読み取りは `on` / `off` | `omarchy dock autohide` |
| `dock.pinned` | desktop id の配列。ユーザーファイルに無いときはパッケージのピンを表示する | `omarchy dock pinned` / `pin` / `unpin` |

このマシンの `shell.json` には `dock` キーがありません。表示上の位置は bottom、自動隠しは off、ピンはパッケージ既定（Nautilus、chromium、foot、omacalc、omawrite、X、YouTube）です。最初の `omarchy dock` 書き込みで、ユーザーファイルに `dock` が作られます。

## 5. ディスプレイ

### モニター

実効状態は `hyprctl monitors all`。このマシンは `DP-2`、1920×1080@60、スケール 1.25、原点 0,0。

焦点モニターのスケールだけはコマンドがあります。

```
omarchy hyprland monitor scaling          # 表示
omarchy hyprland monitor scaling up|down  # 一段
omarchy hyprland monitor scaling 1.5      # 指定
```

配置、解像度、回転、複数枚は `~/.config/hypr/monitors.lua` です。このマシンは全出力に `preferred` とスケール 1.25 を置き、`GDK_SCALE=1` もここで export しています。

```lua
hl.env("GDK_SCALE", "1")
hl.monitor({ output = "", mode = "preferred", position = "auto", scale = 1.25 })
hl.monitor({ output = "DP-2", mode = "2560x1440@144", position = "0x0", scale = 1, transform = 0 })
```

`output = ""` は名前を指定しないモニターです。`transform` は 0 が回転なし、1 が 90°、3 が 270°。

GUI の第2段は、検出した出力ごとにモード、位置、スケール、回転を編集し、`hl.monitor` の行だけをこのファイルへ書き戻します。ファイル先頭の説明コメントは残します。保存後は `hyprctl reload` と `hyprctl configerrors` を実行し、エラーをウィンドウに出します。Hyprland は保存で自動再読込しますが、エラー確認は省略しません。

ノート PC の内蔵画面とミラーは別コマンドです（このマシンはデスクトップなので、ハードウェア検出が偽のときは隠します）。

```
omarchy hyprland monitor internal on|off|toggle|recover
omarchy hyprland monitor internal mirror on|off|toggle|recover
```

輝度は設定というより操作です。`omarchy brightness display`。GUI の対象外でよい。

### 夜間ライト

今すぐのオンオフと、時刻スケジュールは別です。

| 種類 | 操作 | 保存 |
|---|---|---|
| 今すぐ | `omarchy toggle nightlight`。状態は `omarchy toggle nightlight --status` の JSON（`enabled`、`temperature`） | hyprsunset の実行時温度。アイデンティティ（6500K 相当）がオフ |
| スケジュール | `~/.config/hypr/hyprsunset.conf` の `profile { time; temperature }` または `identity = true` | `omarchy restart hyprsunset`。`hyprctl` では検証できない |

このマシンの conf は 07:00 に `identity = true` だけで、色は変わりません。自動で暖色にする例は 20:00 / 4000K で、コメントとして入っています。自動切り替えには `autostart.lua` の `o.launch_on_start("hyprsunset")` も要ります。状態コマンドの結果は `{"enabled":false,"temperature":null}` でした。

第1段の GUI はトグルだけ。スケジュールは第2段で、時刻と色温度の行を編集します。

## 6. 入力

パッケージ既定（`default/hypr/input.lua`）は、コンソールのキーマップから配列を作り、非ラテン配列のときは先頭に `us` を足します。CapsLock は CapsLock のまま、Shift+CapsLock が Compose（`omarchy:shift_caps_compose`）。リピートは 40 / 250、速度 0、タッチパッドはナチュラルスクロールオフ、二本指クリックオン、スクロール係数 0.4。

このマシンの `~/.config/hypr/input.lua` は、その上に次を置いています。

| キー | このマシン | 意味 |
|---|---|---|
| `input.kb_layout` | `us,dk` | 先頭がキーバインドの判定に使われる |
| `input.kb_options` | `omarchy:shift_caps_compose,grp:alts_toggle` | 左Alt+右Alt で配列を切替 |
| `input.repeat_rate` | 40 | |
| `input.repeat_delay` | 300 | 既定は 250 |
| `input.sensitivity` | -0.75 | 既定は 0。マウスとタッチパッド |
| `input.touchpad.natural_scroll` | true | |
| `input.touchpad.clickfinger_behavior` | true | |
| `input.touchpad.scroll_factor` | 0.3 | |
| 端末のスクロール | `o.window("(Alacritty\|kitty\|foot)", { scroll_touchpad = 1.5 })` | |

同じキーは後から書いた方が勝ちます。ネストした `touchpad` テーブルをどこまで置き換えるかは Hyprland の Lua 側の実装に依存します。GUI がこのファイルを生成し直すときは、変えないキーも明示的に書き、`hyprctl getoption` の実効値と突き合わせます。

配列の一覧選択は対話コマンドです。GUI はこの画面を開きます。

```
omarchy setup keyboard
omarchy setup input          # 日本語 mozc、韓国語、中国語。sudo が要る
```

テンプレートにあり、このマシンでは有効になっていないキー（第2段の候補）:

`kb_variant`、`numlock_by_default`、`accel_profile`（`flat` で加速なし）、`disable_while_typing`、`drag_3fg`、3本指ジェスチャ（`hl.gesture`）。

タッチパッドとタッチスクリーンのオンオフはハードウェアがあるときだけです。

```
omarchy toggle touchpad on|off|toggle
omarchy toggle touchscreen on|off|toggle
```

無効化は lua ではなく名前ファイルです（`toggles/hypr/touchpad-disabled-name`）。古い lua フラグは読み込みません。

システムコンソールのキーマップ（このマシンは `jp106` / X11 `jp`）は `localectl` 側で、Hyprland の `kb_layout` とは別です。GUI は両方を表示し、片方を変えたときに他方も変わったように見せません。

## 7. アイドルとロック

`shell.json` の秒数です。アイドルが始まってからの時間。専用の `omarchy` サブコマンドはありません。

| キー | パッケージ既定 | このマシン |
|---|---|---|
| `idle.screensaver` | 150 | 150 |
| `idle.lock` | 300 | 300 |

書き方は `omarchy bar` と同じ原子的 jq です。プログラムは `.idle.screensaver` と `.idle.lock` だけを置き、`NORMALIZE` 相当で他のキーを残します。0 以下は拒否。ロックはスクリーンセーバー以上、という制約を GUI 側で付けてよい（シェル自体はその検査をしていないので、仕様としてアプリが守る）。

スリープしない、は別フラグです。

```
omarchy toggle idle status     # JSON。enabled が true のときスリープしない
omarchy toggle idle stay-awake|allow-idle|toggle
```

実体は `~/.local/state/omarchy/indicators/stay-awake` の有無です。`status` の `tooltip` は次に押す操作の名前で、現在の状態そのものではありません。`enabled: false` かつ tooltip `Stay Awake` は「いまは普通にアイドルする」です。このマシンにはファイルが無く、150 秒でスクリーンセーバー、300 秒でロックします。ファイルがある間は秒数を変えてもロックしません。GUI はその関係を同じページに書きます。

スクリーンセーバー機能そのもののオンオフは `omarchy toggle screensaver`。フラグ `screensaver-off` があるときオフです。

## 8. 既定のアプリ

読み取りは引数なし、書き込みは値を渡します。メニューはこの一覧と `checked` 条件で一致しています。

| 項目 | コマンド | 取り得る値 | このマシン | 書き込み先の例 |
|---|---|---|---|---|
| 端末 | `omarchy default terminal` | alacritty, foot, ghostty, kitty | foot | `~/.config/xdg-terminals.list` |
| ブラウザ | `omarchy default browser` | chromium, chrome, brave, brave-origin, edge, firefox, zen | chrome | `xdg-settings` の default-web-browser |
| エディタ | `omarchy default editor` | code, cursor, zed, sublime_text, helix, vim, emacs, nvim | cursor | 起動子が参照する記録 |
| エージェント | `omarchy default agent` | `omarchy default agent --help` の一覧 | | |
| 音声入力 | `omarchy default dictation` | superwhisper, voxtype など導入済み | | `~/.config/omarchy/defaults/dictation` |

未インストールの選択肢は選べないようにします。メニューは `when` と `disabled` でそれを分けています。GUI も、コマンドが失敗したらその文言を出します。

端末の見た目（フォント以外）は各アプリのファイルです。フォントとサイズは §4 のコマンドが更新します。それ以外を GUI の第1段では開きません。

```
~/.config/alacritty/alacritty.toml
~/.config/foot/foot.ini
~/.config/kitty/kitty.conf
~/.config/ghostty/config
```

変更の反映は `omarchy restart terminal`。

## 9. システム

### 言語

`omarchy language` が `~/.config/omarchy/language` とセッション環境 `~/.config/uwsm/env.d/50-omarchy-language` を書きます。このマシンのファイルは `ja`。一覧は `omarchy language list`。ロケールは `omarchy language locale`。

シェルと、将来の設定アプリは、このファイルを監視して再描画します。表示文字列は翻訳カタログ（`/usr/share/omarchy/default/i18n/`、50 言語）に乗せ、数字と日付は言語の区切りに従います。

`localectl` のシステムロケールは別で、このマシンは `LANG=en_US.UTF-8` のままです。GUI は「表示言語」と「システムロケール」を分けて見せます。

### DNS

`omarchy dns` の値は `Cloudflare`、`Google`、`DHCP`、`Custom`。このマシンは **Cloudflare**。実体は `/etc/systemd/resolved.conf` で、`systemd-resolved` を再読み込みします。sudo が要ります。Custom は対話入力なので、第1段では3つのプリセットだけをボタンにし、Custom は既存のターミナル手順を開きます。

### 電源プロファイル

`omarchy powerprofiles list --active-state` と `omarchy powerprofiles set`。プロファイルは `power-saver`、`balanced`、`performance`。AC とバッテリーで別々に覚えられます（`set ac|battery|autodetect <profile>`）。状態ディレクトリは `~/.local/state/omarchy/powerprofiles/`。このマシンは performance が有効で、power-saver と balanced も選べます。

### そのほか、コマンドで足りるトグル

ハードウェア検出が偽なら行を出しません。

| 項目 | コマンド | 条件 |
|---|---|---|
| Bluetooth 電源 | `omarchy bluetooth power on\|off\|toggle\|is-on` | 再起動後も覚える |
| 通知の沈黙 | `omarchy toggle notification silencing` | 状態は `omarchy-shell notifications isDnd` |
| クラッシュ通知 | `omarchy toggle crash capture` | フラグ `crash-capture-off` |
| サスペンドをメニューから外す | `omarchy toggle suspend` | フラグ `suspend-off` |
| フルスクリーンデスクトップ | `omarchy toggle fullscreen desktop` | バーを隠し、隙間を無くす |

汎用フラグの実体は空ファイル `~/.local/state/omarchy/toggles/<名前>` です。`omarchy toggle <名前> on|off|toggle` と `omarchy toggle enabled <名前>`。Hyprland 用は別で、`toggles/hypr/<名前>.lua` にパッケージのスニペットをコピーします（`omarchy hyprland toggle`）。GUI は両方ともコマンド経由にします。

## 10. 第1段で作る画面

コマンドだけで完結し、lua を生成しない範囲です。

- テーマ一覧と適用、背景の次へ、現在の背景の表示
- フォント一覧と適用、CJK、文字サイズ 9–20
- バーの位置、背景、表示、時計の書式、バッテリーパーセント
- ウィンドウの隙間、角、透明度、1ウィンドウ比率、アニメーション
- ワークスペースの既定レイアウト
- ドックの位置、自動隠し、ピンの追加と削除
- 焦点モニターのスケール
- 夜間ライトの今すぐオンオフ
- アイドル秒数（`idle.*` だけの jq）、スリープしない、スクリーンセーバー
- 既定の端末、ブラウザ、エディタ、エージェント、音声入力
- 言語
- DNS の DHCP / Cloudflare / Google（権限が無ければセットアップを開く）
- 電源プロファイル
- 検出できたときだけ、Bluetooth、タッチパッド、タッチスクリーン

各操作のあと、読み取りコマンドを再度実行して表示を合わせます。書き込みの成功をもって表示を更新しません。

## 11. 第2段

ファイルを所有する範囲だけを生成します。

- **モニター** — `monitors.lua` の `hl.monitor` 行。説明コメントは維持
- **入力** — 上の表のキー。`hyprctl getoption` と照合。`o.window` の行は維持
- **隙間と角の数値** — `looknfeel.lua` の `general.gaps_in`、`gaps_out`、`border_size`、`decoration.rounding`
- **夜間スケジュール** — `hyprsunset.conf` の profile を行編集し、`omarchy restart hyprsunset`
- **バーの並べ替え** — ドラッグの結果を `omarchy bar move` に変換する。JSON を直書きしない

lua を書く処理は、対象ファイルのバックアップを同じディレクトリに取り、一時ファイルへ書いてから `rename` します。`hyprctl configerrors` が空でなければバックアップを戻します。

独自ファイル `~/.config/hypr/gui.lua` を増やすなら、`hyprland.lua` でユーザー require 群のあと、`default.hypr.toggles` の前に一度だけ require します。トグルより後ろには置きません。

## 12. GUI に入れない

次は既存の画面か、手書きのままにします。

- **キーバインド** — `~/.config/hypr/bindings.lua`。追加は `o.bind`、取り換えは `o.rebind`、削除は `hl.unbind`。一覧は `omarchy menu keybindings --print`。第1段は「一覧を見る」「ファイルを開く」まで
- **ウィンドウルール** — `o.window`。構文は Hyprland の版で変わる
- **プラグインのコード** — `omarchy plugin clone` で `~/.config/omarchy/plugins/<id>/` に複製してから編集。パッケージの `shell/plugins/` は編集しない。有効化は `omarchy plugin enable|disable`
- **フック** — `~/.config/omarchy/hooks/<event>.d/`。イベントは `battery-low`、`font-set`、`post-boot`、`post-update`、`pre-refresh-pacman`、`theme-set`
- **セキュリティ、Git、入力メソッド、Custom DNS** — 対話かつしばしば sudo。ボタンは `omarchy-launch-floating-terminal-with-presentation` で既存コマンドを開く
- **カーネル、Plymouth、ハイバネーション、更新チャンネル、工場出荷リセット** — 起動やディスクに触る。設定アプリの対象外
- **キャプチャ** — 操作であって設定ではない。保存先を変える環境変数（`OMASNAP_SCREENSHOT_DIR`、`OMARCHY_SCREENRECORD_DIR`）と `~/.config/omasnap/omasnap.conf` の `[output] autosave` だけ、必要になってから
- **テーマの新規作成** — `colors.toml` と背景ディレクトリ。設定アプリの仕事ではない

`omarchy reinstall` と `omarchy refresh` は、確認ダイアログの奥にしか置きません。

## 13. アプリの形

作るときに合わせる制約です。

- 名前は `omapref`。バイナリ、パッケージ、`.desktop`、Wayland の app id を同じ短い名前にする
- C++ がファイルとプロセスと失敗を持ち、QML がレイアウトとキーを持つ
- `QGuiApplication`。`app.setDesktopFileName` を設定する
- アクセントは `~/.local/state/omarchy/current/theme/colors.toml` を監視する。テーマ適用はファイルの差し替えなので、変化のたびに監視を掛け直す。読めないときは `#FFD60A`
- 角は `hyprctl` の `decoration:rounding`。0 なら直角
- 表示文は `qsTr` / `tr`。言語ファイルは `~/.config/omarchy/language`。`pt-BR` は `pt` に落ち、さらに英語に落ちる
- ユーザーの設定ファイルを壊さない。書くときは隣に書いてから `rename`。捨てる前に確認する
- 失敗（コマンドが無い、権限が無い、`hyprctl configerrors`）はウィンドウに出す
- 画面の無い確認用に、同じ書き込みを `<name> … --json` で呼べるようにする。終了コードは 0 か 1

パッケージ更新でコマンドの引数が変わります。アプリは起動時に `omarchy version` を記録し、知っている 4.5 の範囲から外れていたら、そのページを無効にして理由を出します。未知の `shell.json` キーは保存時に残します。

## 14. このマシンの差分

パッケージ既定と違う、GUI が最初に表示する値です。

| 項目 | 値 |
|---|---|
| ホスト | omarchy。GMKtec NucBox EVO-X2。カーネル 7.2.15-1-omarchy |
| テーマ | Tokyo Night |
| フォント | JetBrainsMono Nerd Font |
| 文字サイズ | 10 px |
| 言語ファイル | ja。システム LANG は en_US.UTF-8。コンソールキーマップは jp106 |
| 端末 / ブラウザ / エディタ | foot / chrome / cursor |
| DNS | Cloudflare |
| 電源 | performance |
| バー | 上、不透明、`bar.transparent: false` が残っている |
| ドック | ファイルにキー無し。読み取りは bottom、自動隠し off |
| アイドル | 150 秒 / 300 秒。stay-awake はオフなので、この秒数でスクリーンセーバーとロックがかかる |
| モニター | DP-2、1920×1080@60、スケール 1.25 |
| 入力 | us,dk、リピート遅延 300、感度 -0.75、ナチュラルスクロール、スクロール係数 0.3 |
| ワークスペース | dwindle。角はテーマ任せ。窓は透明。アニメーションと隙間はあり |
| 夜間ライト | オフ。conf は 07:00 identity |

## 15. 確認に使うコマンド

```
omarchy version
omarchy theme current
omarchy font current
omarchy display text size
omarchy language
omarchy dns
omarchy default terminal
omarchy default browser
omarchy default editor
omarchy bar position
omarchy bar background
omarchy dock position
omarchy dock autohide
omarchy hyprland corners
omarchy hyprland window transparency
omarchy hyprland workspace layout default
omarchy toggle nightlight --status
omarchy toggle idle status
omarchy powerprofiles list --active-state
hyprctl monitors all
hyprctl configerrors
```

仕様の出所は、このマシンの `/usr/share/omarchy/config` と `default`、`~/.config/hypr`、`~/.config/omarchy/shell.json`、`omarchy commands --json`、およびバー実装の `shell/plugins/bar/README.md` です。メニュー定義の正本は `/usr/share/omarchy/default/omarchy/omarchy-menu.jsonc` です。
