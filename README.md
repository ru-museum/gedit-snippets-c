# gedit-snippets-c
Snippets-Plugin written in C for gedit(v51 later)

# 概要
- これは **`Python`** 依存を除くという最新バージョンの方針により外されたプラグイン **`Snippets`** を **Google検索（AI）** を用いて **C 言語**により試作したものです。
- 主に機能的に旧版の再現を努めていますが、以前のものとは操作に若干異なる場合があります。
- その他のプラグインを公開しています：  
[**gedit-emb-terminal**](https://github.com/ru-museum/gedit-emb-terminal)  
Embedded-Terminal-Plugin written in C for gedit ( v51 later )  
//github.com/ru-museum/gedit-emb-terminal  
[**gedit-externaltools-c**](https://github.com/ru-museum/gedit-externaltools-c)  
ExternalTools-Plugin written in C for gedit (v51 later)  
//github.com/ru-museum/gedit-externaltools-c

### 【注意】
- このプラグインは **gedit v51.1** で動作確認していますが利用には十分留意して下さい。
- 以前のバージョン及び `Flatpak` 版での確認は行っていません。

# 作業環境
Debian 7.3.9-1 (2026-12-14) x86_64 GNU/Linux(sid)  
gedit v51.1  
gcc (Debian 16.2.0-9) 16.2.0  
meson 1.12.1

# Snippets の使用方法

## プラグインの配置と有効化
1. プラグインファイル`exttools.plugin`と`libexttools.so`を以下に配置します：
~~~
/.local/share/gedit/plugins/
                        ├── exttools.plugin
                        └── libexttools.so
~~~
2. プラグインを有効化します：  
 Menu（☰） ⇨ 設定（Preferences） ⇨ Plugins  
[レ] &nbsp;&nbsp;**C External Tools**

<!--
## Snippets の追加
1. `Menu`（&#9776;） ⇨ `Tools` ⇨ `Manage Snippets` ⇨ `Snippets Manager` 管理画面を開きます。  

2. `Snippets Manager` 画面左下 `+` ボタンで `Trigger` を追加します。
3. 右面 `Trigger Language` でファイルの種別を設定します（左面の `Language` に連動します）。  
※ エディタでファイル・タイプが設定されていれば自動的にそれに準じます。
4. `Shortcut` (例：`<Shift><Alt>W` など)でも `Snippet` を挿入出来ます。  
※ `Shortcut` は手入力ではなく直接キーを押して設定出来ます。
5. `Edit` 部に挿入する `Snippet` を記述します。  
※ 記述には、プレースホルダーとして `$0` `$1` `$2` などを使い `Tab` で入力の移動を制御出来ます。
5. `Close` ボタンで閉じると内容は保存されます。
6. `Language` で指定されたファイル・タイプの文書で「`Trigger` 文字列 + `Tab`」かショートカットで `Snippet` を挿入出来ます。  
-->
## 管理画面の設定
- `Menu`（&#9776;） ⇨ `Tools` ⇨ `Manage Snippets` ⇨ `Snippets Manager` 管理画面を開きます。  

<table>
  <thead>
    <tr>
      <th>設定項目</th>
      <th>入力オプション</th>
      <th>内容</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td rowspan="2"><b>Filter</b></td>
      <td>Trigger</td>
      <td>Snippet 挿入のトリガーとする文字列（ <code>Trigger 文字列</code> + <code>Tab</code>で動作します）</td>
    </tr>
    <tr>
      <td>Language</td>
      <td>・Snippet 出力対象のファイル・タイプ（<code>Global</code> は全ファイル共通）。<br>・右ペインの <code>Target Language</code> で設定した言語タイプが設定されます。</td>
    </tr>
    <tr>
      <td><b>Target Language</b></td>
      <td colspan="2">・対象とするファイル・タイプ ( 例：<code>js</code>, <code>sh</code> )。<br>
      ・プルダウン・リスト<code>&nbsp;&or;&nbsp;</code>から選択します。</td>
    </tr>
      <td><b>Snippet Content</b></td>
      <td colspan="2">・挿入する Snippet の内容を記述します。<br>
      ・<code>$0</code>で挿入後のカーソル<strong>最終位置</strong>を指定出来ます</td>
    </tr>
  </tbody>
</table>

## スニペットの新規作成
1. 最初に画面左上 `Filter:` で作成対象言語を選びます。
2. 画面左下 `＋` ボタンで新規作成します。
3. `Trigger` 欄に入力された `new_snip` を `Prefix` となる文字列に変更します。  
例：`date`, `adr`(address), `itmz`(itemize)

 | 項目 | 入力値 |
 | --- | --- |
 | Target | new_snip |
 | Language | ファイル・タイプ |

- 新規ドキュメント（無題のドキュメント）の場合は、`Filter:` に `All` が設定されます。  
- ファイル・タイプは、エディタの `Status Bar` で選択されている場合はそのタイプが設定されます。  
- `gedit` が認識できる全言語（c, cpp, python3, rust, go, java, sh, html, css, js, json, xml, makefile など数百種類）をドロップダウンから選べます。
4. `Edit:` 画面に、挿入する `Snippet` を記述します。  

## スニペット例
### (A)
`Trigger`：`date`
~~~
$DATE: $1       
$DATETIME: $2   
$YEAR: $0
~~~
- 開いたドキュメント（指定の `Language`）で`date`を入力して TAB を押すと以下の様に挿入されます。
<pre><code>2026-12-26: &#124;           // 最初のカーソル位置 ⇨ 入力して TAB を押すと $2 にカーソル位置が移動します
2026-12-26 05:24:00:    // 入力して TAB を押すと $0 にカーソル位置が移動します
2026: &#124;                 // 最終カーソル位置		
</code></pre>
### (B)
~~~
 for (${1:int} ${2:i} = 0; ${2:i} < ${3:n}; ${2:i}++) 
~~~
 - スニペットを展開すると、1つ目の `i` を `idx` に書き換えた瞬間に、条件式とインクリメント式の `i` もリアルタイムで  
 `idx` に同時変化します。
 - 2箇所目以降に `$2` と省略表記しても自動的に最初の初期値 `i` が引き継がれます。

### (C)


### (D)



## 動的変数

$DATE、$DATETIME、$YEAR、$FILENAME、$BASENAME、$AUTHOR など）を展開時に評価して自動挿入する機能の実装コードです。
プレースホルダー（$0、$1、${1:default}）の解析より前段階で動的変数を置換するため、たとえば ${1:$FILENAME} のようにプレースホルダーのデフォルト値の中に動的変数を埋め込むことも可能です。

### 対応する動的変数一覧

<table>
  <thead>
    <tr>
      <th>変数</th>
      <th>表記</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>$DATE / ${DATE}</code></td>
      <td>現在の日付（YYYY-MM-DD 形式、例: 2026-12-25）</td>
    </tr>
    <tr>
      <td><code>$DATETIME / ${DATETIME}</code></td>
      <td>現在の日時（YYYY-MM-DD HH:MM:SS 形式）</td>
    </tr>
    <tr>
      <td><code>$YEAR / ${YEAR}</code></td>
      <td>現在の西暦4桁（例: 2026）</td>
    </tr>
    <tr>
      <td><code>$FILENAME / ${FILENAME}</code></td>
      <td>編集中のファイル名（例: main.c、未保存の新規ファイルの場合は Untitled）</td>
    </tr>
    <tr>
      <td><code>$BASENAME / ${BASENAME}</code></td>
      <td>拡張子を除いたファイル名（例: main）</td>
    </tr>
    <tr>
      <td><code>$AUTHOR / ${AUTHOR}</code></td>
      <td>現在のOSユーザの表示名（g_get_real_name()、未設定時はログインユーザ名 g_get_user_name()）</td>
    </tr>
    <tr>
      <td><code>$BASENAME_UPPER</code></td>
      <td>拡張子を除いたファイル名をすべて大文字＋英数字以外の記号をアンダースコア（_）に正規化した文字列<br>
		  （例: my-utils.h → MY_UTILS）。C言語のインクルードガード（`#ifndef` ${1:$BASENAME_UPPER}_H）にそのまま使えます。</td>
    </tr>
    <tr>
      <td><code>$FILENAME_UPPER</code></td>
      <td>ファイル名の大文字変換版（例: main.c → MAIN.C）。</td>
    </tr>
    <tr>
      <td><code>$UUID</code></td>
      <td>GLibの g_uuid_string_random() で生成したUUID v4文字列（例: 550e8400-e29b-41d4-a716-446655440000）。</td>
    </tr>
    <tr>
      <td><code>$CLIPBOARD</code></td>
      <td>現在のクリップボード（GDK_SELECTION_CLIPBOARD）にコピーされているテキスト（空またはテキスト以外の場合は空文字 ""）。</td>
    </tr>
  </tbody>
</table>

• $BASENAME_UPPER: 拡張子を除いたファイル名をすべて大文字＋英数字以外の記号をアンダースコア（_）に正規化した文字列（例: my-utils.h → MY_UTILS）。C言語のインクルードガード（`#ifndef` ${1:$BASENAME_UPPER}_H）にそのまま使えます。
• $FILENAME_UPPER: ファイル名の大文字変換版（例: main.c → MAIN.C）。
• $UUID: GLibの g_uuid_string_random() で生成したUUID v4文字列（例: 550e8400-e29b-41d4-a716-446655440000）。
• $CLIPBOARD: 現在のクリップボード（GDK_SELECTION_CLIPBOARD）にコピーされているテキスト（空またはテキスト以外の場合は空文字 ""）。

## 活用例（スニペット登録例）
1. ファイルヘッダコメント（Trigger: head、Language: c）
~~~
/**
 * @file $FILENAME
 * @author $AUTHOR
 * @date $DATE
 * @brief ${1:Description}
 */
$0
~~~
- `.c` 上で `head` + `Tab` を押すと、ファイル名・作成者・今日の日付が自動入力され、`${1:Description}` が選択状態になります。

2. インクルードガード（Trigger: guard、Language: c）
~~~
#ifndef ${1:$BASENAME}_H
#define ${1:$BASENAME}_H
$0
#endif /* ${1:$BASENAME}_H */
~~~
- `utils.h` 上で `guard` + `Tab` を押すと、ファイル名ベースのガード名（`utils_H`）が3箇所すべてにミラーリングされた状態で展開されます。

3. Markdown リンク挿入（Trigger: link、Language: markdown）markdown
~~~
[${1:リンクテキスト}](${2:$CLIPBOARD})$0
~~~
- **ブラウザでURLをコピー**した状態で `link` + `Tab` を押すと、リンクテキスト入力後に Tab でクリップボードのURLがデフォルト値として入った括弧内へ移動します。
- `$0` `$1`... を設定すると、入力後 `TAB` で移動が出来ます。
~~~
/* コードサンプル */
$DATE: $1
$DATETIME: $2
$YEAR: $0     // 最終移動位置
~~~
- `Snippet` データは、設定ファイル `.ini` として`Import` と `Outport`が可能です。

## Snippets の`Import` と `Outport`
- `Snippet` データは、設定ファイル `.ini` として`Import` と `Outport`が可能です。
- 保存場所は `/.config/gedit/c-snippets/snippets.ini` です。

## Snippets Manager にショートカットキー（Accelerator）の設定機能
追加し、エディタ上でそのショートカットキーを押すだけでスニペットを即座に展開できる実装です。

追加される機能の仕様

1. Snippets Manager でのショートカット設定UI:
	• 右ペインの Target Language の隣（または下）に Shortcut: ボタン とクリアボタン（×）を追加します。
	• ボタンをクリックしてキーボードの任意の組み合わせ（例: Ctrl+Alt+F や F5 など）を押すと、GTK のアクセラレータ文字列（<Primary><Alt>f 等）として記録・表示されます（Esc でキャンセル、BackSpace で解除）。
2. INI ファイルへの永続化とインポート/エクスポート対応:
	• snippets.ini に shortcut=<Primary><Alt>f の形式で保存・読み込みを行います。
3. エディタでのショートカットキー直接展開:
	• 編集中のエディタでショートカットキーを押すと、現在の言語モードに一致するスニペット（または Global スニペット）を検索し、トリガー文字を入力していなくてもカーソル位置に即座に展開します（動的変数・プレースホルダー・ミラーリングもすべて動作します）。






# 自身によるコンパイル
- `exttools.c` を修正したい、或いは自身でコンパイルする場合は以下の手順で出来ます：
## 必要なビルド用パッケージ（依存関係）
- ビルドには以下の開発用ヘッダ（-dev / -devel）と `meson`（或いは `gcc`）が必要です。  
• libgedit-tepl-dev / libgedit-gtksourceview-dev / libgedit-amtk-dev  
• libpeas-dev  
• libgtk-3-dev
- コンパイラによる容量差は以下の通りです：

| コンパイラ | 容量(KiB) |   
| --- | --- |
| `Meson.build` | 138.1 |   
| `gcc` | 80.2 | 

## （A）Meson.build
- `project` 名`gedit-c-exttools`は自由に変更可能です： 
~~~
project('gedit-c-exttools', 'c')
~~~
- 場合により`libpeas-1.0`が必要な時は以下にします：
~~~
peas_dep = dependency('libpeas-1.0')
~~~
- 通常 **`build`** 時は`prefix`を `.local` に指定します：
~~~
$ meson setup build --prefix=$HOME/.local
$ ninja -C build install
~~~
`/.local/share/gedit/plugins` 以下にインストールされます。

## （B）gcc
- `gcc` でもコンパイル可能です：
~~~
$ gcc -shared -fPIC exttools.c $(pkg-config --cflags --libs gedit libpeas-2) -o libexttools.so
~~~
　　⇨ 作業ディレクトリ内に libexttools.so が生成されます。  
  
　システムにインストールします：
~~~
$ cp libexttools.so exttools.plugin ~/.local/share/gedit/plugins/
~~~




# TODO 
- 同一番号のプレースホルダー同期（ミラーリング）: 上記の ${2:i} のように同じ番号を複数箇所に書いたとき、1箇所目を書き換えると他の箇所もリアルタイムに同時書き換えされる機能
- 動的変数（$DATE、$FILENAME など）の展開: 展開時に現在の日付や編集中のファイル名を自動挿入する機能


# 利用上の注意 
- 利用に当たっては著作権に配慮し、以下の「**AI による概要**」を参考にして下さい。

## Googleの規約上の扱い
- 所有権の主張なし：Googleの生成AI関連規約では、ユーザーが作成したオリジナルコンテンツについて、Googleが所有権を主張しない旨が定められています。
- 他者への類似出力：Googleは同一または類似のコンテンツを他者に対して生成する権利などを留保しています。
- 禁止事項の遵守：他者の知的財産権（著作権・商標権）やプライバシー・肖像権を侵害するコンテンツの作成・配布は禁止されています。詳細はGoogleの生成 AI の使用禁止に関するポリシーで確認できます。

## google検索のaiでアプリ開発 著作権侵害

#### AI による概要

Googleの検索やAI機能を使ってアプリ開発をする場合、既存のプログラムや素材と酷似し、かつ「依拠性（既存のものを参考にして作ったこと）」と「類似性」が認められると著作権侵害になる可能性があります。
検索のAI回答やチャットAIで得たコードをそのままアプリに組み込む際は、次の点に気をつけてください。

#### 著作権侵害が問題になりやすいポイント

- 既存コード・素材との一致：AIが出力したコードやUI・画像素材が、他人の著作物と高い類似性を持つとリスクが高まります。
- 依拠性：AIが学習データや検索結果をもとに生成した出力に、元の表現が色濃く残っていると「依拠性」が争点になり得ます。
- 公開・商用利用時のリスク：自分だけで動かす段階より、ストア配信や販売・配布をする段階の方が権利者から指摘・請求されるリスクが大きくなります。
- AI生成物自身の著作権：人間が道具として使い、創作的な工夫や修正を加えた場合は著作物になり得ますが、AIが自律的に作っただけの部分には原則として著作権が発生しません。

#### 実用上の対策

- 人間による確認と書き換え：AIの出力をそのまま使わず、構造や実装を自分で確認・修正し、独自の工夫を加えます。
- 類似コードや素材のチェック：不自然なほど特徴的な処理や素材がないか確認し、必要に応じて検索などで類似物を調べます。
- ライセンス・利用規約の確認：外部ライブラリや画像・音声などの素材を混ぜる場合は、それぞれのライセンス条件（商用可か、クレジット表記が必要かなど）を確認します。





