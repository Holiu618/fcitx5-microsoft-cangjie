### 用 Fcitx5 實作的模仿微軟倉頡輸入行為的輸入法

跟微軟倉頡一樣的輸入行為

#### 依賴項
`cmake` `pkg-config` `extra-cmake-modules` `libfcitx5core-dev` `libfcitx5utils-dev` `libcanberra-dev`

#### 從原始碼構建和安裝
```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

* `data/cangjie3.txt`：倉頡第三代碼表（Author: Roy Hiu-yueng Chan / chinesecj.com 倉頡之友‧馬來西亞）
* 詳見 `data/cangjie3.txt` 標頭
* 此碼表沒有完全等於微軟倉頡，但基本常用字排列方法都一樣
