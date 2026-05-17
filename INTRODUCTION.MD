軟件全稱  Universal Config & Streaming Backup (UCSB)

一、 系統架構匯總 (System Architecture)
1. 服務端

-    角色： 中繼站、元數據管理中心、備份數據倉庫

    存儲分佈：

        /data/ucs/collective/: 
        共享池。存儲各機器的軟體列表、系統信息（CPU/USB）及公用配置文件。

        /data/ucs/backups/{machine_id}/: 
        私人區。基於機器 ID 隔離，僅來源機可訪問。

-    技術棧： C 語言、SQLite (管理元數據)、TCP Sockets (TLS 加密)。

2. 客戶端 (Arch Linux Desktop/Laptop)

-    角色： 配置執行者、數據流上傳者。

-    特性： 無緩存流式傳輸。備份時直接將數據推向 Socket，不佔用本地磁碟空間

二、 功能模塊詳細定義
1. 配置路由系統 (The Config Router)

- 核心的交互構想，人性化管理。

- 命令行交互： cpcfg <軟件id> <機器id>

        cpcfg vim desktop_arch 
        —— 將台式機的 vim 配置抓取到當前機器。

處理流程：

- 檢測階段： 檢查本地是否安裝該軟體。若無，調用 pacman -S 詢問安裝。

- 比對階段： 拉取遠程配置，執行 diff。將路徑中的 /home/old_user 替換為當前的 $HOME。

- 衝突處理： 彈出警告，顯示差異，由用戶決定覆蓋、放棄或手動合併。

- 原子更新： 寫入 .tmp 文件，確認無誤後 rename()，保證配置不損壞。

2. 集體管理 (Collective Intelligence)

-    自動化收集： 客戶端定時上傳 pacman -Qqe 列表及 lsusb 等硬體信息。

-    共享邏輯： 其他機器可以讀取此池中的數據，實現「軟體同步」而非單純的「文件拷貝」。

3. 流式私人備份 (Streaming Private Backup)

    無緩存機制： * 客戶端執行：tar -cvf - /etc /home | ucs_client --stream

-   數據直接進入內存 Buffer 並發射，不落盤。



-   若文件內容未變（Hash 一致），新快照僅是指向舊文件的指針，極大節省 PVE 存儲空間。