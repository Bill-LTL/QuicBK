# Universal Config & Streaming Backup (UCSB) 系統設計規格書

本文件為 UCSB 項目的核心架構與需求規格書，旨在實現跨機器的配置按需路由（Config Routing）與無緩存流式系統備份（Streaming Backup）。

---

## 一、 系統核心哲學
1. **權力歸於用戶**：不進行全自動的配置覆蓋，同步觸發完全由用戶透過指令控管。
2. **數據流過內存**：備份不經過客戶端硬碟緩存，直接流向服務端。
3. **配置按需路由**：以軟體為最小單元，精準自指定機器抓取配置。
4. **權限徹底隔離**：共享池（Collective）全網互通，私人備份（Private）僅限源機器訪問。

---

## 二、 系統架構與數據流

### 1. 服務端 (Ubuntu or others)
* **職責**：元數據管理、集體池分發、流式數據落地與快照化。
* **數據庫**：採用 SQLite3 進行併發控制與狀態記錄。

### 2. 客戶端 (Arch Linux Desktop/Laptop)
* **職責**：本地環境監控（Pacman 列表/硬體指紋）、流式發送（Pipe 攔截）。

---

## 三、 服務端存儲路徑結構 (Storage Layout)
```text
/data/ucs_manager/
├── ucs_server.db          # SQLite 數據庫
├─  ucs_server.log         # LOGS
├── collective/            # 集體管理池 (全端共享)
│   ├── software_lists/    # 各機上傳的軟件列表 (.json)
│   └── configs/           # 共享配置文件庫
│       ├── desktop_01/    # 存放該機器提交的共享版配置
│       └── laptop_02/
└── backups/               # 私人備份區 (嚴格隔離)
    ├── machine_id_A/      # 按機器 UUID 區分
    │   ├── latest -> ./2026-05-16_01/  # 軟鏈接指向最新快照
    │   ├── 2026-05-15_01/ # 增量快照 (重複文件使用 Hard Link)
    │   └── 2026-05-16_01/ 
    └── machine_id_B/
```


## 四、 項目文件目錄架構 (File Directory)

```text
ucsb/
├── common/                # 共享定義（雙端引用）
│   ├── protocol.h         # 定義封包結構(UCS_Header) 與消息類型常量
│   ├── config_keys.h      # 定義各類配置文件的枚舉 ID (VIM, ZSH, etc.)
│   └── utils.c/h          # 日誌、哈希計算 (SHA256)、字符串替換 ($HOME 轉換)
│
├── server/                # 服務端程序
│   ├── main.c             # 守護進程入口，處理併發連接
│   ├── storage.c/h        # 負責文件 IO、流式寫入、硬鏈接邏輯
│   ├── db_manager.c/h     # SQLite 接口，管理機器與配置映射表
│   └── auth.c/h           # 機器 ID 與 Token 驗證邏輯
│
├── client/                # 客戶端程序 (部署於 Arch Linux)
│   ├── main.c             # CLI 入口，解析 cpcfg 或 sysbackup 指令
│   ├── collector.c/h      # 掃描本地軟件列表 (pacman -Q) 與系統指紋
│   ├── streamer.c/h       # 流式發送核心 (Pipe 攔截 tar 輸出並轉發)
│   ├── ui_manager.c/h     # 處理終端 Diff 顯示與用戶確認交互
│   └── gui/               # 圖形界面模塊
│       ├── main_window.ui # GTK/Qt 界面佈局文件
│       └── gui_logic.c    # 界面按鈕回調與後端通信
│
└── Makefile               # 分開編譯 server 與 client
```

## 五、 日誌系統設計 (Logging System)

為了確保系統的穩定性與可追溯性， UCSB 採用雙端獨立落地的日誌機制。日誌格式採用標準的「時間戳 | 級別 | 機器 | 行為 | 詳情」，方便後續使用 `grep` 進行檢索。

### 1. 服務端日誌 (Server-side Log)
* **存放路徑**：`/data/ucs_manager/ucs_server.log`（以及寫入 SQLite 的 `SystemLog` 表中進行雙重備份）。
* **記錄對象**：所有涉及網絡通訊、權限驗證、數據落地（上傳/下載/備份）的宏觀事件。
* **日誌格式範例**：
  ```text
  [2026-05-16 00:00:00] [INFO] [Auth] Machine 'desktop_01' authenticated successfully.
  [2026-05-16 00:00:00] [INFO] [Collective] Machine 'desktop_01' uploaded config for app 'vim'. (Hash: a1b2c3d4)
  [2026-05-16 00:00:00] [INFO] [Collective] Machine 'laptop_02' requested and downloaded config 'vim' (Source: desktop_01).
  [2026-05-16 00:00:00] [INFO] [Backup] Starting streaming full backup for 'laptop_02'.
  [2026-05-16 00:00:00] [INFO] [Backup] Streaming full backup for 'laptop_02' completed. Total size: 14.2 GB.
  [2026-05-16 00:00:00] [WARN] [Auth] Connection denied: Invalid token from IP 192.168.1.150.