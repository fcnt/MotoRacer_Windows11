# 『Moto Racer』PC版 Windows 11 再構築キット

このキットは、1997年のPC版『Moto Racer』のCDイメージからゲームとBGMを取り出し、Windows 11で遊べるフォルダーを作ります。初回は「1. 必要なもの」から進めてください。すでにプレイ用フォルダーがある場合は「3. ゲームプレイ手順」から始められます。

## 1. 必要なもの

- **Windows 11（64ビット）のPC**。元のディスクデータとは別に、再構築先のドライブに作業用の空き容量を約1 GB以上用意してください。検証したディスクから作成したプレイ用フォルダーは約612 MBです。
- **プレイヤー向け再構築キット** `moto-racer-win11-kit.zip`。実行用のPythonとビルド済みの互換DLLを同梱しているため、Python、Clang、Windows SDKのインストールは不要です。ゲーム本体と音声は手元のCDイメージから用意します。
- **市販PC版CDのデータトラックと音声トラック**。データは `MOTORACER_01.iso`、音声は同じCDから取り出した `MOTORACER_02.wav` ～ `MOTORACER_13.wav` を用意します。通常はすべて同じフォルダーに置きます。ISOはMode 1の2,352バイトセクター形式とISO 9660の2,048バイトセクター形式に対応します。WAVは44.1 kHz・ステレオ・16ビットPCMで、44バイトヘッダーのCDリップを使います。
- **7-Zip**。CDイメージを読み出すために使います。標準の場所にインストールしていない場合は、`7z.exe` のあるフォルダーを `PATH` に追加してください。初回の再構築には外部ファイルを取得できるインターネット接続が必要です。取得済みファイルでオフライン構築する方法もあります。

## 2. インストール手順（初回のみ）

1. **キットを展開します。** エクスプローラーでZIPを右クリックし、「すべて展開」を選びます。展開後、`Build-Moto-Racer.cmd` が入っている `moto-racer-win11` フォルダーを開きます。
2. **ディスクの場所と保存先に合わせて、AまたはBを実行します。** CD付属のセットアップを実行する工程はありません。

   **A. ISOとWAVを同じフォルダーに置いた場合**

   **`Build-Moto-Racer.cmd` をダブルクリックし、ISOファイルのパスを入力してEnterを押します。** エクスプローラーの「パスのコピー」で取得したパスを貼り付けられます。キット内の `build\MotoRacer` にプレイ用フォルダーが作られます。

   **B. WAVの場所やゲームの保存先を指定する場合**

   エクスプローラーのアドレスバーに `cmd` と入力し、開いたコマンドプロンプトで各パスを自分の環境に合わせて実行します。

   ```bat
   Build-Moto-Racer.cmd "D:\CDImages\MOTORACER_01.iso" --audio-dir "D:\CDImages\Audio" --output "D:\Games\MotoRacer"
   ```

   `--audio-dir` にはWAVを置いたフォルダー、`--output` にはゲームを保存する新しいフォルダーを指定します。指定は一方だけでも構いません。保存先がすでに存在する場合は、別のフォルダー名を指定してください。

3. **完了を確認します。** `Ready:` と起動ファイルのパスが表示され、保存先に **`Play Moto Racer.cmd`、`MOTO.EXE`、`Moto Racer Disc.iso`、`data`、`Music`** がそろっていれば完了です。`Music` にはBGMの `Track02.wav` ～ `Track13.wav` が入ります。

ビルド中に外部の展開ツールと互換DLLを取得します。オフラインで実行する場合は、`build.py` の `DEPS` に記載されたファイルを指定名で用意し、`--dependency-cache "D:\MotoRacerDeps"` をビルドコマンドに追加してください。SHA-256照合の対象はこれらの外部ファイルです。

## 3. ゲームプレイ手順

1. **プレイ用フォルダーを開きます。** 既定ではキット内の `build\MotoRacer`、手順Bの例では `D:\Games\MotoRacer` です。
2. **`Play Moto Racer.cmd` をダブルクリックします。** Windowsが `Moto Racer Disc.iso` をマウントし、ゲームが英語・全画面で起動します。起動時のデモは `Esc` で進められます。
3. **メインメニューで `Play Solo` を選びます。** 矢印キーで項目を移動し、`Enter` で決定します。1レース遊ぶ場合は `Single Race` を選び、コースとバイクを決めます。
4. **走行中は設定した入力機器を使います。** キーボードの既定操作は `↑` で加速、`←`・`→` で操舵です。ゲームパッドの設定と操作は下の表を参照してください。

### XInputゲームパッドで遊ぶ

起動前にXbox互換のXInputゲームパッドを接続します。初回はキーボードで **Options → Controller → JOYSTICK → Accept** と進みます。ゲームは接続されているXInputパッド1台を使います。メニューはキーボードで操作し、キーボードで走行する場合は `Controller` を `KEYBOARD` に戻します。

| レース中の操作 | ゲームパッドの既定割り当て |
| --- | --- |
| 操舵 | 左スティックまたは十字キーの左右 |
| 加速 | RT または A |
| ブレーキ | LT または B |

割り当てはゲーム内の `Config` で確認・変更できます。RT・LTは旧ゲームのボタン入力として動作します。

次回からは起動ファイルを開くだけで遊べます。終了後に仮想CDを外す場合は、エクスプローラーで `MOTO_RACER` ドライブを右クリックし、「取り出し」を選びます。セーブや設定をバックアップする場合は、ゲームを終了してからプレイ用フォルダー全体をコピーしてください。

## 4. Windows 11での動作と困ったとき

| 項目 | 動作と確認する場所 |
| --- | --- |
| 画面表示 | 起動時にDirect3Dと全画面を指定します。DDrawCompatの32ビット版が旧DirectDrawと初期Direct3Dの描画を仲介し、ゲームが要求する16ビット色をエミュレートします。ゲームフォルダー内の設定は `DDrawCompat.ini` です。 |
| ディスク確認 | 起動スクリプトが元のデータトラックをマウントします。「Could not mount Moto Racer Disc.iso」が出る場合は、同じフォルダーの `Moto Racer Disc.iso` をエクスプローラーで右クリックして「マウント」を選び、起動スクリプトを開き直します。 |
| BGM | 元のWAVを、互換DLLがCD音声として再生します。BGMが流れない場合は、`Music` に `Track02.wav` ～ `Track13.wav` がそろっていることと、ゲーム内の音量設定を確認してください。 |
| 展開エラー | `DISK1/data.z` や `MOTO.EXE` が見つからない場合は、指定したISOとディスクの収録内容を確認してください。WAVのエラーでは、表示されたトラック番号のファイル名・保存場所・PCM形式を確認してください。 |
| 別リビジョン | ISO・書庫・ゲーム実行ファイルを固定ハッシュで照合する工程はありません。ビルドには対応するファイル構成、32ビットPE実行ファイル、および互換DLLに差し替え可能な参照先が必要です。起動後のディスク確認はゲーム側の仕様に依存します。 |

### 互換化の仕組み

展開には7-Zipとidecompを使います。起動時に必要な旧インストーラーの設定は `mrreg032.dll` がゲームに渡します。画面表示はDDrawCompat、BGMはDirect-WinMMが担当します。`mrmmx.dll` はWAVのサンプル数からCDの毎秒75フレーム単位でトラック長を返し、XInputをゲームが使うWinMMジョイスティック入力に変換します。ゲーム実行ファイルの変更箇所は設定用と音声・入力用のDLL参照先です。[idecomp](https://github.com/lephilousophe/idecomp) · [DDrawCompat v0.7.2](https://github.com/narzoul/DDrawCompat/releases/tag/v0.7.2) · [Direct-WinMM v2.3.2](https://github.com/Jione/Direct-WinMM/releases/tag/v2.3.2) · [MicrosoftのXInput資料](https://learn.microsoft.com/windows/win32/xinput/getting-started-with-xinput)

## 5. 動作確認の範囲・公開とライセンス

Windows 11の検証機では、タイトルとメニューの表示、シングルレースの開始、キーボードでの加速・操舵を確認しました。描画ログではDirect3Dのハードウェア描画と16ビットの `R5G6B5` を確認しました。CD音声は全12トラックの認識とトラック02の再生を確認しました。ゲームパッドは模擬XInputで加速・操舵・ブレーキを確認しました。実機のゲームパッド、マルチプレイ、市販の別リビジョンでの起動は未検証です。

このリポジトリの独自ソース・設定・文書にはMITライセンスを適用します。外部ツールは各配布元のライセンスに従い、ゲーム・映像・音声の権利は各権利者に帰属します。[MITライセンス](LICENSE)

### ソースからのビルドと配布版の作成

`moto-racer-win11-source.zip` から作業する場合は、Python 3.11以降、LLVM（`clang.exe` と `lld-link.exe`）、Windows 10または11 SDKのx86用ライブラリを用意します。ソースからプレイ用フォルダーを作る場合は、7-Zipも用意します。

```powershell
py -3 build.py "D:\CDImages\MOTORACER_01.iso"
py -3 package-release.py "D:\Tools\python-3.12.10-embed-amd64.zip" "moto-racer-win11-kit.zip"
```

上の1行目はゲームのローカル再構築、2行目は利用者に渡すキットの作成です。配布版には公式のWindows x64用組み込みPythonとそのライセンスを収録します。[Pythonの組み込み配布版の資料](https://docs.python.org/3.12/using/windows.html#the-embeddable-package)

GitHubにはソースと文書を登録し、プレイヤー向けキットはリリースに添付できます。ゲームの出力先には、Gitの管理対象外になる既定の `build` か、リポジトリの外を選んでください。
