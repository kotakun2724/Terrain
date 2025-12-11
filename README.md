# OpenGL C++ Project for macOS

このプロジェクトはmacOS上でOpenGLとC++を使用した開発環境です。

## 要件

- macOS
- Xcode Command Line Tools (clang++が利用可能)
- GLFW3ライブラリ（付属）
- GLAD OpenGLローダー（付属）

## プロジェクト構造

```
opengl-mac/
├── Makefile                    # ビルド設定
├── README.md                   # このファイル
├── src/
│   └── main.cpp               # メインプログラム
└── dependencies/
    ├── include/               # ヘッダーファイル
    │   ├── GLFW/
    │   ├── glad/
    │   └── KHR/
    ├── library/               # ライブラリファイル
    │   └── lib-universal/
    └── src/
        └── gl.c              # GLAD OpenGLローダー実装
```

## ビルドと実行

### 基本的なビルド
```bash
make
```

### ビルドと実行
```bash
make run
```

### デバッグビルド
```bash
make debug
```

### クリーンアップ
```bash
make clean
```

### 再ビルド
```bash
make rebuild
```

### ヘルプ
```bash
make help
```

## サンプルプログラム

付属の`src/main.cpp`は以下の機能を持つ基本的なOpenGLアプリケーションです：

- GLFW使用したウィンドウ作成
- OpenGL 3.3 Core Profileコンテキスト
- GLADによるOpenGL関数ローディング
- 基本的なレンダリング（カラフルな三角形）
- ESCキーで終了

## カスタマイズ

- `src/main.cpp`を編集してプログラムをカスタマイズ
- 追加のソースファイルは`Makefile`の`SOURCES`変数に追加
- コンパイラフラグは`CXXFLAGS`と`CFLAGS`で調整可能

## トラブルシューティング

### コンパイルエラー
- Xcode Command Line Toolsがインストールされているか確認：`xcode-select --install`
- clang++が利用可能か確認：`which clang++`

### ライブラリエラー
- GLFW3ライブラリが`dependencies/library/lib-universal/`にあることを確認
- macOSフレームワーク（OpenGL, Cocoa, IOKit, CoreVideo）が利用可能か確認

## OpenGL バージョン

このプロジェクトはOpenGL 3.3 Core Profileを使用しています。古い固定機能パイプライン（immediate mode）のコードも互換性のために含まれていますが、モダンなOpenGL開発では頂点シェーダーとフラグメントシェーダーの使用を推奨します。
