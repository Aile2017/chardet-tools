# 3ツール比較: Vim runtime/lang での文字コード判定

`uchardet-cli` / `chardet-cli` / `ced-cli` の3ツールを使い、Vimの `runtime/lang`
（メニュー翻訳ファイル群、`C:\usr\msys64\tmp\git\vim\runtime\lang`）配下 153 ファイル
すべてに対して文字コード判定を実行し、結果を比較した記録。

生データ・インタラクティブな表は [`lang-comparison-data.tsv`](lang-comparison-data.tsv) と
[`lang-comparison.html`](lang-comparison.html)（ブラウザで直接開ける自己完結HTML）を参照。

## 前提: ファイル名はエンコーディングを保証しない

このディレクトリのファイルは `menu_<lang>.<encoding>.vim` という命名だが、実体は以下の3種類に分かれる。

| 分類 | 件数 | 内容 |
|---|---|---|
| ビルド関連（`Makefile` 等） | 4 | いずれもテキストファイル |
| stub（1KB未満） | 97 | `source <sfile>:p:h/menu_xx.vim` の1行だけを含む include ファイル。中身はほぼ純ASCII |
| content（1KB以上） | 52 | 実際に翻訳文字列を含む本体ファイル |

**153ファイル中 97個（約63%）はファイル名の拡張子に関わらず中身が実質ASCII**であり、
名前が示すエンコーディングとは無関係。実際にエンコーディングの検証に意味があるのは
content の52ファイルのみ。

## 結果サマリー（content 52ファイル対象）

- 3ツールすべての判定が一致: **33 / 52 (63%)**
- いずれかが不一致: **19 / 52**
- ファイル名が示すエンコーディングに、3ツールの**誰も一致しなかった**ファイル: **5件**
  - `menu_chinese_gb.936.vim`（名目 cp936） → GB18030 / GB18030 / GB2312
  - `menu_is_is.latin1.vim`（名目 latin1） → UTF-8 / ISO-8859-2 / ISO-8859-10
  - `menu_it_it.latin1.vim`（名目 latin1） → ISO-8859-16 / windows-1252 / ISO-8859-10
  - `menu_nl_nl.latin1.vim`（名目 latin1） → MAC-CENTRALEUROPE / ISO-8859-2 / windows-1257
  - `menu_tr_tr.cp1254.vim`（名目 cp1254） → ISO-8859-9 ×3（cp1254とISO-8859-9はトルコ語では
    ほぼ同じ文字集合なので実質的には近い判定）

## 傾向

- **UTF-8の判定は3ツールとも完全一致**（不一致ゼロ）。マルチバイト列はエントロピーが高く
  統計的に識別しやすいため。
- **不一致は単バイト系エンコーディング（ISO-8859-*, windows-125x, Mac系）に集中。**
  文字の出現頻度分布が近いため、統計的手法では原理的に区別が難しい領域。
- 今回のサンプルでは **chardet が windows-1252 に誤爆する傾向**がやや目立った
  （例: `menu_cs_cz.iso_8859-2.vim`, `menu_pl_pl.iso_8859-2.vim`, `menu_sl_si.latin2.vim` など）。
- **ced-cli は純ASCIIファイルに対して常に `unknown` を返す。**
  これは `ced_c_api.cc` の実装で `ASCII_7BIT` / `UNKNOWN_ENCODING` の場合に空文字列を返す
  仕様であり、バグではなく意図的な「シグナルなし」の表現。

## 判定精度は入力データ量に強く依存する

`menu_pt_pt.utf-8.vim`（67バイト）は好例: 内容のほとんどがASCIIで、非ASCII文字は
"Portugu**ê**s" の1文字分のみ。この乏しい手がかりのため3ツールの判定が
`windows-1258` / `ISO-8859-9` / `UTF-8`（正解）と大きく割れた。
短い・非ASCII比率が低いファイルほど誤判定リスクが高い。

## 結論

**「どのツールが一番優れているか」を一概に決めるのは難しい。**

- UTF-8のような自己記述性の高いエンコーディングでは3ツールとも高い信頼性。
- 単バイト系エンコーディングの識別は原理的に曖昧さが残り、ツールごとに得意不得意がある。
- 今回のサンプルはヨーロッパ言語の単バイトエンコーディングに偏った特殊なデータセットであり、
  CJKや大規模UTF-8文書を含むより偏りのないサンプルでの再検証が望ましい。
- 実運用では複数ツールの併用、あるいは用途に応じたフォールバック順の決定が現実的な対応。

## 再現方法

```
nmake -f vcc.mak
# release\ に *.dll を配置した上で
for %f in ("<対象ディレクトリ>\*") do (
  release\uchardet-cli.exe "%f"
  release\chardet-cli.exe "%f"
  release\ced-cli.exe "%f"
)
```
