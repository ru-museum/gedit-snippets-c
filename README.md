# gedit-snippets-c
Snippets-Plugin written in C for gedit(v51 later)

# 【重要】
- 現在、一部 BUG が見つかり配布を一時停止しています。  
- 新規作成中ですので近日中に配布を再開します。  
### BUG
プレイスホルダ($0、$1)の以下の**特別な例**で処理にクラッシュが生じています。 
その他は正常に動作しています。
~~~
スニペット例: <h${1:1}>$0</${1}>
~~~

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
1. プラグインファイル`csnippet.plugin`と`libcsnippet.so`を以下に配置します：
~~~
/.local/share/gedit/plugins/
                        ├── csnippet.plugin
                        └── libcsnippet.so
~~~
2. プラグインを有効化します：  
 Menu（☰） ⇨ 設定（Preferences） ⇨ Plugins  
[レ] &nbsp;&nbsp;**C Snippets**

## 管理画面(`Snippets Manager`)の設定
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
      <td><b>Search</b></td>
      <td colspan="2">・<code>Trigger</code> 或いは <code>Content</code> の検索が出来ます。</td>
    </tr>
    <tr>
      <td><b>Target Language</b></td>
      <td colspan="2">・対象とするファイル・タイプ ( 例：<code>js</code>, <code>sh</code> )。<br>
      ・プルダウン・リスト<code>&nbsp;&or;&nbsp;</code>から選択します。</td>
    </tr>
    <tr>
      <td><b>Shortcut</b></td>
      <td colspan="2">・<code>None(Click to set)</code> にフォーカスすると <code>Press shortcut keys...(Esc to cancel)</code> に変わります。カーソルを当て設定したいキーの組合せを同時に押して入力します（例：<code>Shift+Alt+W</code>）。</td>
    </tr>
    <tr>
      <td><b>Edit</b></td>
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
- `gedit` が認識できる全言語（c, cpp, python3, rust, go, java, sh, html, css, js, json, xml, makefile など数百種類）をドロップダウンから選べます。`Global` は全てのドキュメントに共通です。
4. `Edit:` 画面に、挿入する `Snippet` を記述します。  

## 活用例（スニペット登録例）
- `Snippet` データは、設定ファイル `.ini` として`Import` と `Export`が可能です。

#### (A) カーソル位置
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
#### (B) 条件式とインクリメント
~~~
 for (${1:int} ${2:i} = 0; ${2:i} < ${3:n}; ${2:i}++) 
~~~
 - スニペットを展開すると、1つ目の `i` を `idx` に書き換えた瞬間に、条件式とインクリメント式の `i` もリアルタイムで  
 `idx` に同時変化します。
 - 2箇所目以降に `$2` と省略表記しても自動的に最初の初期値 `i` が引き継がれます。
#### (C) ファイルヘッダコメント
`Trigger`: `head`、`Language`: `c`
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
#### (D) インクルードガード
`Trigger`: `guard`、`Language`: `c`
~~~
#ifndef ${1:$BASENAME}_H
#define ${1:$BASENAME}_H
$0
#endif /* ${1:$BASENAME}_H */
~~~
- `utils.h` 上で `guard` + `Tab` を押すと、ファイル名ベースのガード名（`utils_H`）が3箇所すべてにミラーリングされた状態で展開されます。

#### (E) Markdown リンク挿入
`Trigger`: `link`、`Language`: `markdown`
~~~
[${1:リンクテキスト}](${2:$CLIPBOARD})$0
~~~
- **ブラウザなどでURLをコピーした状態**（クリップボード）で `link` + `Tab` を押すと、`URL`が（`$2`）内に貼付けられ、[リンクテキスト]欄にリンク先を入力後 `Tab` を押すと（`$2`:`URL`）内へ移動し、更に `Tab` を押すと末尾`$0`へ移動します。

## 動的変数
- `$DATE`、`$DATETIME`、`$YEAR`、`$FILENAME`、`$BASENAME`、`$AUTHOR` などを展開時に評価して自動挿入する機能です。
- プレースホルダー（`$0`、`$1`、`${1:default}`）の解析より前段階で動的変数を置換するため、たとえば `${1:$FILENAME}` のようにプレースホルダーのデフォルト値の中に動的変数を埋め込むことも可能です。
- `Snippets Manager` 下部でも一部参照出来ます。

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
      <td>拡張子を除いたファイル名をすべて大文字＋英数字以外の記号をアンダースコア（_）に正規化した文字列（例: my-utils.h → MY_UTILS）。C言語のインクルードガード（`#ifndef` ${1:$BASENAME_UPPER}_H）にそのまま使えます。</td>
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

## 環境変数
- `Snippets` の使用法も含め以下を参照して下さい：  
[**Apps/Gedit/Plugins/Snippets**](https://wiki.gnome.org/Apps/Gedit/Plugins/Snippets)  
//wiki.gnome.org/Apps/Gedit/Plugins/Snippets)  
- 使用出来る gedit の**環境変数**は以下のものがあります。

| 環境変数 | 値の取得内容 | 
| --- | --- | 
| $GEDIT_SELECTED_TEXT | The currently selected text |
| $GEDIT_CURRENT_WORD | The word where the cursor currently is |
| $GEDIT_FILENAME | The full filename of the document, empty string when the document isn't saved yet |
| $GEDIT_BASENAME | The basename of the filename of the document, empty string when the document isn't saved yet  |
| $GEDIT_SELECTED_TEXT | The currently selected text |
| $GEDIT_CURRENT_WORD | The word where the cursor currently is |
| $GEDIT_CURRENT_LINE | The line where the cursor currently is |
| $GEDIT_CURRENT_LINE_NUMBER | The line number where the cursor currently is |
| $GEDIT_CURRENT_DOCUMENT_URI | The current document uri |
| $GEDIT_CURRENT_DOCUMENT_NAME | The current document name (the document basename) |
| $GEDIT_CURRENT_DOCUMENT_SCHEME | The current document uri scheme (file/ftp/ssh) |
| $GEDIT_CURRENT_DOCUMENT_PATH | The current document path (for local files) |
| $GEDIT_CURRENT_DOCUMENT_DIR | The current document directory |
| $GEDIT_CURRENT_DOCUMENT_TYPE | The current document content type |
| $GEDIT_CURRENT_DOCUMENTS_URI | List of uris of all open documents |
| $GEDIT_CURRENT_DOCUMENTS_PATH | List of paths of all open documents |


## Snippets データの`Import` と `Export`
- `Snippet` データは、設定ファイル `.ini` として`Import` と `Export`が可能です。  
（`Snippets Manager` 画面左下のボタン `Import snippets from INI file` `Export all snippets to INI file`）
- 保存場所は `/.config/gedit/c-snippets/snippets.ini` となります。

# 自身によるコンパイル
- `csnippet.c` を修正したい、或いは自身でコンパイルする場合は以下の手順で出来ます：
## 必要なビルド用パッケージ（依存関係）
- ビルドには以下の開発用ヘッダ（-dev / -devel）と `meson`（或いは `gcc`）が必要です。  
• libgedit-tepl-dev / libgedit-gtksourceview-dev / libgedit-amtk-dev  
• libpeas-dev  
• libgtk-3-dev

## （A）Meson.build
- `project` 名`gedit-c-snippets`は自由に変更可能です： 
~~~
project('gedit-c-snippets', 'c')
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
$ gcc -shared -fPIC csnippet.c $(pkg-config --cflags --libs gedit libpeas-2) -o libcsnippet.so
~~~
　　⇨ 作業ディレクトリ内に libcsnippet.so が生成されます。  
  
　システムにインストールします：
~~~
$ cp libcsnippet.so csnippet.plugin ~/.local/share/gedit/plugins/
~~~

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





