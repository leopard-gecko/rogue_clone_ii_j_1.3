# ローグ・クローン２ 日本語版１.３ UTF-8対応移植版

移植版配布番号：001

[English](README_en.md)

このディレクトリには、太田純さんが作成されたMS-DOS用「ローグ・クローン２　日本語版１.３」のソースを、macOS・Linux・Windows向けに移植したものが含まれています。元ソースの日本語文字列はUTF-8へ変換し、古いDOS/termcap系の画面処理は、UTF-8の表示幅を扱える小さなANSI端末レイヤーに置き換えています。

移植版の配布番号は原典のバージョン番号とは別に管理します。ゲーム内の `v` コマンドの表示は原典のままです。

## ゲームの遊び方

原典の案内書を現移植版に合わせて改訂した [ROGUE.txt](ROGUE.txt) を参照してください。
原典の文書は `original-docs/` に変更せずに収録しています。

## ビルドに必要なもの

このソースは、macOSと一般的なLinuxのどちらでも、環境側の標準Cコンパイラを使うことを想定しています。Makefileでは `CC ?= cc` としているため、通常はその環境で標準のCコンパイラとして設定されている `cc` が使われます。必要に応じて `make CC=clang` や `make CC=gcc` のように明示することもできます。

macOSでは、Xcode Command Line Toolsが必要です。未導入の場合は、ターミナルで以下を実行してインストールしてください。

```sh
xcode-select --install
```

Linuxでは、ディストリビューションに応じてCコンパイラと `make` を含む開発用パッケージをインストールしてください。例: Debian/Ubuntu系では以下のようにします。

```sh
sudo apt install build-essential
```

Fedora系では、環境に応じて以下のようにします。

```sh
sudo dnf install gcc make
```

日本語表示・日本語入力を使う場合は、端末とロケールがUTF-8になっている必要があります。`locale` コマンドの出力に `UTF-8` または `utf8` が含まれていることを確認してください。

## Windows版

Windows向けの利用方法、MSYS2 UCRT64でのビルド、配布用ZIP作成については [README_Windows_ja.md](README_Windows_ja.md)（英語版は [README_Windows_en.md](README_Windows_en.md)）を参照してください。このREADMEではmacOS・Linuxでの利用を説明します。

## configureを使うビルド設定

このソースはMakefileだけでもビルドできますが、配布用や複数の設定を作る場合は、手書きの軽い `configure` を使って `config.mk` を作成できます。`configure` はMakefileやconfig.hを生成しません。

標準設定で設定ファイルを作る場合:

```sh
./configure
make clean
make
```

実行ファイル名を指定する場合:

```sh
./configure --program=roguec2j
make clean
make
```

生成ファイルのディレクトリをまとめて指定する場合:

```sh
./configure --program=roguec2j --file-dir="$HOME/.roguec2j"
make clean
make
```

英語版やオリジナル版を使う場合:

```sh
./configure --default-language=en --program=roguec2e
make clean
make

./configure --original --program=roguec2-original
make clean
make
```

主なオプションは以下です。

```text
--prefix=DIR                   インストール先の基準ディレクトリ [/usr/local]
--exec-prefix=DIR              実行ファイル用の基準ディレクトリ [$(prefix)]
--bindir=DIR                   実行ファイルのインストール先 [$(exec_prefix)/bin]
--docdir=DIR                   文書ファイルのインストール先 [$(datarootdir)/doc/$(PROGRAM)]
--program=NAME                 実行ファイル名 [rogue]
--file-dir=DIR                 生成ファイルをまとめるディレクトリ
--save-file=FILE               通常セーブファイル名 [$(PROGRAM).save]
--score-file=FILE              得点ファイル名 [$(PROGRAM).scores]
--esave-file=FILE              緊急セーブファイル名 [$(PROGRAM).esave]
--screen-file=FILE             画面保存ファイル名 [$(PROGRAM).screen]
--default-language=LANG        ビルドする言語: ja または en [ja]
--japanese                     --default-language=ja の互換エイリアス
--english                      --default-language=en の互換エイリアス
--original                     英語・カラー無効・TOPSCO無効のオリジナル版をビルド
--enable-color                 カラー表示を有効化 [標準]
--disable-color                カラー表示を無効化
--enable-topsco                同一プレイヤー名の複数スコア記録を有効化 [標準]
--disable-topsco               同一プレイヤー名は最高得点のみ記録
--cc=CC                        Cコンパイラを指定 [cc または $CC]
```

`CC`、`CFLAGS`、`CPPFLAGS`、`LDFLAGS`、`LDLIBS` は環境変数として指定できます。`make install` では `DESTDIR` も使えます。

`configure` を使わずに、`make english` や `make original` を使うこともできます。

## ビルド

コンパイラ、言語、ビルドオプション、実行ファイル名や生成ファイルのパスを変更した場合、必要なオブジェクトファイルは自動的に再ビルドされます。設定を変更しない場合は従来どおり差分ビルドになります。

`./configure` を使った場合は、生成された `config.mk` の内容に従ってビルドされます。`./configure` を使っていない場合、標準のビルドは日本語UTF-8版です。通常は環境側の標準Cコンパイラ `cc` を使います。

```sh
make
```

使用するコンパイラを明示したい場合は、以下のように指定できます。

```sh
make CC=clang
make CC=gcc
```

英語版のターゲットを明示することもできます。

```sh
make english
```

`make english` は、同じmacOS/POSIX向けANSIカラー、TOPSCO、UTF-8端末/入力処理を使いながら、`-DJAPAN` を外して英語メッセージ分岐でビルドします。

生成される実行ファイルは標準では以下です。

```sh
./rogue
```

## インストール

macOS・Linuxともに、ビルドした実行ファイルと文書を `make install` でインストールできます。他のRogueと実行ファイル名が重複しないようにするには、例えば以下のようにします。

```sh
./configure --program=roguec2j
make
sudo make install
```

標準のインストール先は以下のとおりです。この例では `--program=roguec2j` を指定しています。

- 実行ファイル: `/usr/local/bin/roguec2j`
- README、`ROGUE.txt`、`LICENSE.txt`、`original-docs/`: `/usr/local/share/doc/roguec2j/`

`--program` を指定しない場合、標準の実行ファイル名は `rogue` です。インストール先は `--prefix`、`--bindir`、`--docdir` などで変更できます。

インストール後は、実行ファイルのディレクトリが `PATH` に含まれていれば、任意のディレクトリから以下のように起動できます。

```sh
roguec2j
```

### 管理者権限を使わないインストール

ホームディレクトリ内にインストールする場合は、例えば以下のようにします。

```sh
./configure --prefix="$HOME/.local" --program=roguec2j
make
make install
```

`$HOME/.local/bin` が `PATH` に含まれていない場合は、以下のように追加してください。次回以降のシェルでも有効にするには、使用しているシェルの設定ファイル（zshでは `~/.zshrc` など）に同じ行を記載してください。

```sh
export PATH="$HOME/.local/bin:$PATH"
```

### パッケージ作成用のインストール

パッケージ作成時などは `DESTDIR` を指定できます。

```sh
./configure --prefix=/usr --program=roguec2j
make clean
make
make DESTDIR=/tmp/pkgroot install
```

## アンインストール

インストール時と同じソースディレクトリで、同じ設定のまま以下を実行してください。

```sh
sudo make uninstall
```

管理者権限を使わずにインストールした場合は、`sudo` を付けずに実行してください。

```sh
make uninstall
```

インストール時に `PROGRAM`、`PROG`、`prefix`、`DESTDIR` などを `make` の引数で指定した場合は、アンインストール時にも同じ引数を指定してください。

インストールされた実行ファイル、README、`ROGUE.txt`、`LICENSE.txt`、原典文書が削除されます。通常セーブファイル、緊急セーブファイル、得点ファイル、画面保存ファイルは削除されません。

## 実行ファイル名とローカル保存ファイル名

ビルド時に `PROGRAM` または `PROG` を指定すると、実行ファイル名を変更できます。`PROG` は `PROGRAM` の短い別名です。得点ファイル、通常セーブ、緊急セーブ、画面保存ファイルも同じベース名に連動します。

例:

```sh
make clean
make PROGRAM=roguec2j-ja
./roguec2j-ja
```

短い別名でも同じ指定ができます。

```sh
make clean
make PROG=roguec2j-ja
./roguec2j-ja
```

この場合、以下のようなローカルファイルが作成・使用されます。

```text
roguec2j-ja.scores
roguec2j-ja.save
roguec2j-ja.esave
roguec2j-ja.screen
```

`FILEDIR` を指定すると、標準の生成ファイルを指定したディレクトリにまとめられます。通常の `make` や実行時には、このディレクトリは自動作成されません。`make install` を実行した場合だけ、`FILEDIR` で指定したディレクトリも作成します。

```sh
make PROGRAM=roguec2j FILEDIR="$HOME/.roguec2j"
```

短い別名でも同じ指定ができます。

```sh
make PROG=roguec2j FILEDIR="$HOME/.roguec2j"
```

この場合、標準では以下のファイルが使われます。

```text
$HOME/.roguec2j/roguec2j.scores
$HOME/.roguec2j/roguec2j.save
$HOME/.roguec2j/roguec2j.esave
$HOME/.roguec2j/roguec2j.screen
```

`SAVEFILE`、`SCOREFILE`、`ESAVEFILE`、`SCREENFILE` を指定すると、それぞれのファイル名を個別に上書きできます。個別指定は `FILEDIR` より優先されます。

```sh
make PROGRAM=roguec2j FILEDIR="$HOME/.roguec2j" SCOREFILE=$HOME/.roguec2j/roguec2j.scr
```

`PROGRAM` / `PROG` は英語版やオリジナル版のターゲットとも組み合わせられます。

```sh
make english PROGRAM=roguec2-en
make original PROGRAM=roguec2-original
make english PROG=roguec2-en
make original PROG=roguec2-original
```

両方を指定した場合は `PROGRAM` が優先されます。`PROGRAM` / `PROG` には、シェルで安全に扱える単純なファイル名を指定してください。空白やパス区切り文字を含む名前は想定していません。通常セーブファイル名は、実行時の `file:` オプションでも上書きできます。

## 日本語UTF-8入力

この移植版では `setlocale(LC_ALL, "")` を呼び出し、同梱の端末レイヤーがUTF-8を文字単位で扱います。プレイヤー名、好きな果物、セーブファイル名、アイテムの呼び名などにUTF-8の日本語を入力できます。

例:

```sh
ROGUEOPTS='name:ブルー・ミーニー,fruit:りんご' ./rogue
```

文字入力欄では以下の操作ができます。

- Backspace / Delete はUTF-8文字を1文字ずつ削除します。
- Ctrl-U は入力中の行を消去します。
- 長い入力は末尾を表示し、入力内容自体は保持します。
- 絵文字の表示幅は端末に依存します。結合文字・複合絵文字・国旗絵文字の表示や一括削除は対象外です。
- 文字入力中や確認入力待ちではカーソルを表示し、マップ再描画中は再び非表示にします。

## 終了確認

macOS・Linuxでは、Ctrl-\（SIGQUIT）による終了時にも確認が表示されます。Qコマンドによる終了確認は従来どおりです。

## カラー表示

この移植版では、MS-DOS版にあった `COLOR` オプションをmacOS/POSIX向けに有効にしています。古い色属性はANSIカラーエスケープシーケンスへ変換されるため、Terminal.app、iTerm2、そのほかANSI互換端末で動作します。

カラーは標準で有効です。カラー有効時はゲーム画面の背景を黒にし、通常のメッセージやステータスなどの非マップ文字は白で表示します。背景の黒はANSI 256色の16番を使って指定します。これにより、白背景・黒文字の端末プロファイルでも、黒背景に黒文字が重なって見えなくなることや、一部の端末で黒背景がダークグレーに見えることを防ぎます。

カラーを無効にするには以下のように指定します。

```sh
ROGUEOPTS='nocolor' ./rogue
```

元ソースの `map` オプションも使用できます。これはマップ上の5種類の表示色を指定します。

1. 壁・扉・通路: `-|#+`
2. 床: `.`
3. 怪物: `A`-`Z`
4. アイテム・罠・階段など: `%!?/=)]^*:,`
5. プレイヤー

標準設定は以下です。

```sh
ROGUEOPTS='map:cbmyg' ./rogue
```

色指定に使える文字は以下です。大文字にすると明るい色になります。

- `w` 白/標準
- `r` 赤
- `g` 緑
- `y` 黄
- `b` 青
- `m` マゼンタ
- `c` シアン
- `W`, `R`, `G`, `Y`, `B`, `M`, `C` は明るい色

ゲーム中に `o` で開くオプション画面にも、`color` と `map` が表示されます。

## セーブファイルと得点ファイル

Makefileでは `TOPSCO` が標準で有効です。そのため、得点は単純な上位10件として記録され、同じプレイヤー名でも複数の得点が別々の記録として残ります。

標準では、得点ファイルはカレントディレクトリに以下の名前で保存されます。

```sh
./rogue.scores
```

`PROGRAM=roguec2j-ja` または `PROG=roguec2j-ja` でビルドした場合は、得点ファイル名は以下になります。

```sh
./roguec2j-ja.scores
```

生成ファイルを特定のディレクトリへまとめたい場合は、`./configure --file-dir=DIR` または `make FILEDIR=DIR` を使います。通常の `make` や実行時には、このディレクトリは自動作成されません。`make install` を実行した場合だけ、`FILEDIR` / `--file-dir` で指定したディレクトリも作成します。

```sh
./configure --program=roguec2j --file-dir="$HOME/.roguec2j"
make clean
make
```

`directory:` オプションを使うと起動時に指定ディレクトリへ移動します。ただし通常セーブ・再開の相対パスは起動時の作業ディレクトリを基準とします。配布用ビルドでは `FILEDIR` / `--file-dir` による指定を推奨します。`directory:` を指定していない場合に `~/rogue.scores` へ保存する処理は、この移植版では行いません。

`rogue.save`、`rogue.esave`、`rogue.screen` などのローカルファイルも、標準ではゲームが使用している作業ディレクトリに保存されます。`PROGRAM` / `PROG` や `FILEDIR` を変更した場合、これらの名前や保存先も連動します。

セーブ・得点・画面保存ファイルは同じディレクトリに一時ファイルを作り、書き込みとクローズが成功した後に置き換えます。保存先には書き込み権限が必要です。セーブ時の最上行に日本語や絵文字がある場合は、従来のセーブデータの末尾にUTF-8の表示内容を追加します。通常セーブではファイル名、緊急セーブでは保存直前のメッセージを再表示します。同じOS・ABIの旧形式のセーブも読み込めますが、旧版で失われた文字は復元できません。追加データ付きのセーブは旧版では読み込めません。ASCIIのみの場合のセーブ形式と得点形式は変更していません。画面保存はUTF-8のテキスト（改行LF）です。同じ得点ファイルへの複数プロセスからの同時書き込みは対象外です。

## 削除した古い互換分岐

このUTF-8対応移植版では、現在の対象環境に合わせてソースを整理しています。MS-DOS、LSI C、Turbo C、BSD 4.2/System Vの古い端末差異など、すでに不要になった互換分岐は削除しました。

歴史的な互換スイッチとして意図的に残しているのは `ORIGINAL` だけです。これは一部のソースで、元のルールセットと日本語版/拡張版の挙動を区別するために使われています。

MS-DOS分岐にあった実用的な表示オプション、特に `color` と `map` は、macOS/POSIX向けANSI端末レイヤー上で引き続き利用できます。

## アニメーションとカーソル表示

この移植版では、Rogue 5.4系の移植版に合わせ、走る、投擲、魔法の矢、ドラゴンの炎などを1コマずつ再描画し、30ミリ秒程度の短い遅延を入れています。高速な現代の端末でも移動の様子が目視できます。`jump` オプションが有効な場合、走行時の逐次表示と遅延は従来通り省略されます。

カラー有効時、通常のコマンド入力待ちではプレイヤー位置に実カーソルを表示しません。一方で、文字入力、オプション編集、スペースキーによる確認待ちなど、カーソルがある方が操作しやすい場面ではカーソルを表示します。

## オリジナル版ビルド

元のClone IIに近い英語版としてビルドする場合は、以下を使います。

```sh
make clean
make original
```

このターゲットでは、ソース内の `ORIGINAL` 分岐を有効にし、カラー表示とTOPSCOを無効にします。macOS/POSIX、UTF-8端末/入力、得点ファイル修正などの移植部分は維持されます。通常プレイには標準ビルドを推奨します。

## クリーン

```sh
make clean
```

実行ファイルとオブジェクトファイルを削除します。`make clean` と `make distclean` では、セーブファイル、得点ファイル、緊急セーブファイル、画面保存ファイルは削除しません。`FILEDIR` / `--file-dir` や個別のファイル名指定を使用した場合も同様です。

`configure` で作成した `config.mk` と `config.log` も削除する場合は以下を使います。

```sh
make distclean
```

## ライセンス

ライセンスおよび権利表記については、ソース配布用の `LICENSE.txt` を参照してください。

原典の利用・配布条件と全5文書は `original-docs/` に収録しています。
`original-docs/utf8/README.DOC.txt` で太田純氏の著作権に関する原文を確認できます。
原典文書の内容はMS-DOS版のものであり、現在の移植版の仕様とは異なる場合があります。
