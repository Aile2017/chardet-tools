# chardet-tools

Windows 向け文字コード判定 CLI ツール集。[GreenPad](https://github.com/Aile2017/GreenPad) が対応する3つの判定ライブラリをコマンドラインから使えるようにしたものです。

## ツール一覧

| ツール | 使用 DLL | ライブラリ |
|---|---|---|
| `uchardet-cli.exe` | `uchardet.dll` | [uchardet](https://gitlab.freedesktop.org/uchardet/uchardet/) (Mozilla 派生) |
| `chardet-cli.exe` | `chardet.dll` | [libchardet](https://github.com/Aile2017/chardet) |
| `ced-cli.exe` | `ced.dll` | [compact_enc_det](https://github.com/Aile2017/compact_enc_det) (Google) |

## 使い方

```
toolname [file...]
```

- ファイル指定なし → 標準入力から読み込み
- ファイル1つ → 検出結果のみ出力
- ファイル複数 → `filename: CHARSET` 形式で1行ずつ出力

```
uchardet-cli.exe README.md
chardet-cli.exe file1.txt file2.txt
type unknown.txt | ced-cli.exe
```

## DLL の配置

各 `.exe` と同じフォルダに対応する DLL を置いてください。

- `uchardet.dll` — [Aile2017/uchardet](https://github.com/Aile2017/uchardet) の `dist/msvc-x64-release/libuchardet.dll` を `uchardet.dll` にリネームして配置
- `chardet.dll` — chardet リポジトリからビルド
- `ced.dll` — compact_enc_det リポジトリからビルド

## ビルド方法

MSVC (x64) 環境で：

```
nmake -f vcc.mak
```

生成物は `release\` フォルダに作成されます。
