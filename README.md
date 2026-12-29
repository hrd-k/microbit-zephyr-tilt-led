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
│   ├── tilt_xy.c
│   └── tilt_level.c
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

新規環境の場合は `.zephyr-workspace` の中で次のようにビルドします（前回の環境を再利用する場合は上記の再利用用コマンドを使います）。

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

## 実験3：センサーの更新周波数（発展）

待機時間を `POLL_MS 1` にすると、読み取りを試みる頻度を増やせます。ただし50Hzのセンサーは20msに1回更新され、1msに1回新しい値が得られるわけではありません。

センサー自身の更新周波数（ODR）を変更するには、`prj.conf` の設定を変更します。ODRの設定は1つだけ指定します。

| ODR | 更新間隔（公称） | 設定 |
|---|---:|---|
| 50Hz | 20ms | `CONFIG_LIS2DH_ODR_4=y` |
| 100Hz | 10ms | `CONFIG_LIS2DH_ODR_5=y` |
| 200Hz | 5ms | `CONFIG_LIS2DH_ODR_6=y` |
| 400Hz | 2.5ms | `CONFIG_LIS2DH_ODR_7=y` |

`POLL_MS` を5にそろえ、50Hzと200Hzで再ビルド・書き込みして比較してください。通信や演算、LED更新にも時間がかかるので、これは実際の読み取り周期や応答時間を保証するものではありません。

[Zephyrのドライバ設定（使用版）](https://github.com/nrfconnect/sdk-zephyr/blob/3758bcbfa5cd749d977e2600b6687104b8948243/drivers/sensor/lis2dh/Kconfig)、[LSM303AGRの仕様書](https://www.st.com/resource/en/datasheet/lsm303agr.pdf)

## 発展：前後の傾き

`extras/tilt_xy.c` は上下左右の9か所に光の点を表示する発展サンプルです。元の `src/main.c` を別の場所に控え、`extras/tilt_xy.c` の内容を `src/main.c` に貼り付けて再ビルドします。50msで、左右・前後の傾きをそれぞれ3段階に分けます。上下が逆の場合は `Y_DIRECTION` を -1 に変更できます。

## 発展：5×5の全25か所で水準器風の表示

`extras/tilt_level.c` の内容を `src/main.c` に貼り付け、`prj.conf` の `CONFIG_LIS2DH_ODR_4=y` を `CONFIG_LIS2DH_ODR_6=y` に変更します（既に200Hzならそのまま）。同じコマンドで再ビルド・書き込みします。前のコードに戻す場合は元の `main.c` と `prj.conf` を保存しておいてください。

左右・前後をそれぞれ5段階に分け、全25か所に1点を表示します。待機5ms・ODR200Hz。閾値0.6/1.8 m/s²、ヒステリシス0.12 m/s²、簡易平滑化で境界のちらつきを抑えます。実機の向きに合わせてX_DIRECTION=1、Y_DIRECTION=-1です。下げた側へ点が移動する表示です（気泡のように上げた側へ動かしたい場合は両方の符号を反転）。

斜めに傾けると、X/Yが別々の境界を越えるため階段状・ジグザグに動くことがあります。連続的な角度測定器ではなく、傾きを5段階ずつに分けた学習用表示です。

## 実機確認（2026年12月29日）

- 500ms版：水平・左・右の各LED位置が期待どおりに点灯。
- 50ms版・1ms版：いずれも動作。待機時間を短くするほど機敏になると感じた（体感比較）。
- 待機5msでODR50Hzと200Hz：いずれも動作し、体感で差を感じた。
- XY版：前後・左右・斜めの9か所すべての点灯を確認。
- 25点版：ちらつきなし。Y軸反転後、前後左右とも下げた側に点灯することを確認。斜めは段階状の移動。

使用したmicro:bit v2での確認結果です。応答時間・正確なセンサー実行周期を測定した結果ではありません。別のセンサーを搭載する基板は未確認です。

## バージョンとライセンス

前回と同じ nRF Connect SDK v2.6.1（Zephyr 3.5.99）、Zephyr SDK 0.17.4、west 1.5.0、Ubuntu 22.04。
教材ソース・設定はMITライセンスです。Zephyr/SDK等の取得物は含みません。
