# 実験！ micro:bitで楽しく学ぶ Zephyr RTOS ～傾けると動くLED～

はらけん工房の教材。前回の[LED点灯・点滅の記事](https://note.com/haraken_works/n/nabf8dc8f4305)の続編です。
micro:bit v2 の内蔵加速度センサーで傾きを読み、5×5のLEDに光の点を表示します。はんだ付け・外付けセンサー不要。HEXは同梱しません。

## 用意するもの

- micro:bit v2（本教材はLSM303AGR搭載機向け）
- データ通信対応USBケーブル
- x64版Windows 11、Docker Desktop（WSL 2）、VS CodeとDev Containers拡張機能
- 初回のみネット接続と十分な空き容量

micro:bit v2にはセンサー違いの版があります。本教材が使用するZephyrのボード設定はLSM303AGR用です。すべてのv2での動作を保証するものではありません。[公式ハードウェア資料](https://tech.microbit.org/hardware/2-2-revision/#motion-sensor)

**書き込みで基板の既存プログラムやフラッシュ上のデータが失われる場合があります。** 校正済み測定器などとして使用中の基板ではなく、実験用のmicro:bitをご使用ください。

## 環境構築

ZIPを展開し、README.md と .devcontainer が直接入っている `microbit-zephyr-tilt-led` フォルダをVS Codeで開きます。前回の教材は変更しなくて構いません。Dev Containerを利用する手順とバージョンは前回と同じです。

```text
microbit-zephyr-tilt-led/
├── .devcontainer/
│   ├── devcontainer.json
│   └── Dockerfile
├── src/
│   └── main.c
├── extras/
│   └── tilt_xy.c
├── .gitignore
├── CMakeLists.txt
├── prj.conf
├── LICENSE
└── README.md
```

Docker Desktopを起動し、VS Codeで Ctrl+Shift+P → **Dev Containers: Reopen in Container**。コンテナのターミナルで次を上から1行ずつ実行します。

```bash
west init -m https://github.com/nrfconnect/sdk-nrf --mr v2.6.1 -o=--depth=1 .zephyr-workspace
cd .zephyr-workspace
west update --narrow -o=--depth=1
python -m pip install -r zephyr/scripts/requirements.txt
```

前回の取得済みワークスペースを共有する必要はありません。新しい教材内に独立した環境が作られます。取得済みの場合は初期化を繰り返さず、`.zephyr-workspace` へ移動します。通信エラーは同じ west update を再試行し、成功してから次へ進みます。

## 前回の開発環境を再利用する場合

前回の教材フォルダの直下に、今回の教材フォルダ `microbit-zephyr-tilt-led` を置きます。前回のコンテナを開き、前回の `.zephyr-workspace` の中から以下を実行できます。前回のソース・ビルド先は変更しません。

```bash
west build -b bbc_microbit_v2 -d ../microbit-zephyr-tilt-led/build ../microbit-zephyr-tilt-led
```

以降のビルドもこのコマンドを使います。生成されるHEXは今回の教材フォルダにあります。

## 実験1：左右の傾き

`.zephyr-workspace` の中でビルド：

```bash
west build -b bbc_microbit_v2 -d ../build ..
```

成功後、Windows側の `build\zephyr\zephyr.hex` をUSB接続した `MICROBIT` ドライブへコピー。LED面を上に向け、USBケーブル側を奥、金色の端子側を手前にして、左右をゆっくり傾けます。

- 水平：中央の1点
- 左側を下げる：左端の1点
- 右側を下げる：右端の1点

左右が逆の場合は `src/main.c` の `X_DIRECTION` を 1 から -1 に変え、再ビルド・再書き込みしてください。×の表示はセンサーの初期化・読み取りのエラーを表します。接続ではなく搭載センサーの版も確認してください。

## 実験2：反応する速さ

`#define POLL_MS 500` を `50` に変更し、同じコマンドで再ビルド、書き込み。読み取り間隔を変えて、ゆっくり・素早く傾けたときの反応を比べます。センサー自体の出力更新は50Hzのままです。500ms/50msは待機時間であり厳密な周期や遅延の保証値ではありません。

## 発展：前後の傾き

`extras/tilt_xy.c` は上下左右の9か所に光の点を表示する発展サンプルです。元の `src/main.c` を別の場所に控え、`extras/tilt_xy.c` の内容を `src/main.c` に貼り付けて再ビルドします。50msで、左右・前後の傾きをそれぞれ3段階に分けます。上下が逆の場合は `Y_DIRECTION` を -1 に変更できます。

## バージョンとライセンス

前回と同じ nRF Connect SDK v2.6.1（Zephyr 3.5.99）、Zephyr SDK 0.17.4、west 1.5.0、Ubuntu 22.04。
教材ソース・設定はMITライセンスです。Zephyr/SDK等の取得物は含みません。
