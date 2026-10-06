# UCSB Community Software Index Specification

## 1. 概述

UCSB Community Software Index（以下簡稱 Index）是一份由社區維護的 JSON 資料庫，用於描述 Linux 軟件的配置、資料及其他需要備份的文件。

Index 負責描述：

- 軟件的唯一 ID
- 軟件名稱
- 軟件版本適用範圍
- 不同版本對應的備份路徑
- 路徑的資料類型
- 路徑是否為必要資料

Index 不負責直接保存：

- Linux 發行版
- 套件管理器
- 套件版本資料
- 已安裝軟件列表

這些資訊由 UCSB Core 從系統 Package Backend 中取得。

---

# 2. 基本結構

Index 的根元素必須為 JSON Array。

```json
[
    {
        "name": "Software Name",
        "id": "software_id",
        "versions": [
            {
                "range": "*",
                "paths": [
                    {
                        "path": ".config/example",
                        "type": "config",
                        "required": true
                    }
                ]
            }
        ]
    }
]
```

---

# 3. Software Object

每一個 Software Object 代表一個軟件。

```json
{
    "name": "Google Chrome",
    "id": "google_chrome",
    "versions": [...]
}
```

## 3.1 `name`

類型：

```text
string
```

人類可讀的軟件名稱。

例如：

```json
"name": "Google Chrome"
```

要求：

- 必須存在
- 不得為空
- 用於 UI 顯示
- 不作為軟件唯一識別符

---

## 3.2 `id`

類型：

```text
string
```

軟件的穩定唯一識別符。

例如：

```json
"id": "google_chrome"
```

要求：

- 必須存在
- Index 中必須唯一
- 不得包含版本號
- 不得包含發行版名稱
- 不應因軟件名稱變化而修改

推薦格式：

```text
google_chrome
mozilla_firefox
vscode
```

---

# 4. `versions`

類型：

```text
array
```

表示該軟件不同版本所使用的配置規則。

每個版本規則包含：

```json
{
    "range": "...",
    "paths": [...]
}
```

---

# 5. `range`

類型：

```text
string
```

表示該規則適用的軟件版本範圍。

版本範圍採用 Semantic Versioning（SemVer）風格的比較語法。

支持：

```text
*
=1.2.3
>1.2.3
>=1.2.3
<1.2.3
<=1.2.3
```

以及組合條件：

```text
>=1.2.0 <2.0.0
```

例如：

```json
"range": ">=2.0.0 <3.0.0"
```

表示：

```text
2.0.0 <= version < 3.0.0
```

---

# 6. 特殊版本範圍 `*`

```json
"range": "*"
```

表示：

> 所有版本都適用。

如果軟件的配置路徑在不同版本之間沒有變化，應優先使用 `*`，避免建立不必要的版本規則。

例如：

```json
{
    "range": "*",
    "paths": [
        {
            "path": ".mozilla/firefox",
            "type": "config",
            "required": true
        }
    ]
}
```

---

# 7. 版本匹配

UCSB 在執行備份時，首先從 Package Backend 得到實際軟件版本。

例如：

```text
Software ID:
google_chrome

Installed Version:
140.0.7339.82
```

然後：

```text
Installed Version
        ↓
匹配 Index versions[].range
        ↓
取得對應 paths
```

例如：

```json
{
    "id": "example",
    "versions": [
        {
            "range": "<2.0.0",
            "paths": [
                {
                    "path": ".example",
                    "type": "config",
                    "required": true
                }
            ]
        },
        {
            "range": ">=2.0.0",
            "paths": [
                {
                    "path": ".config/example",
                    "type": "config",
                    "required": true
                }
            ]
        }
    ]
}
```

當系統版本為：

```text
1.8.0
```

使用：

```text
.example
```

當系統版本為：

```text
2.1.0
```

使用：

```text
.config/example
```

---

# 8. 版本重疊

同一 Software Object 的不同版本規則**不應存在重疊範圍**。

錯誤：

```json
[
    {
        "range": ">=2.0.0",
        "paths": [...]
    },
    {
        "range": ">=3.0.0",
        "paths": [...]
    }
]
```

因為：

```text
3.0.0
```

同時匹配兩個規則。

Index Validator 必須拒絕這種情況。

---

# 9. 未匹配版本

如果 UCSB 找不到適用的版本規則：

```text
Installed version
        ↓
沒有匹配 range
```

UCSB 不應自行猜測配置路徑。

建議行為：

```text
WARNING:
No matching index rule for software version.
```

並將該軟件標記為：

```text
UNSUPPORTED_VERSION
```

這比錯誤地備份錯誤的配置文件安全。

---

# 10. 缺少版本資訊

如果 Package Backend 能確認軟件已安裝，但無法取得版本：

```text
version = unknown
```

UCSB 可以匹配：

```text
"*"
```

但不能匹配：

```text
">=2.0.0"
```

因此：

```text
unknown version
        ↓
只能使用 *
```

如果沒有 `*` 規則，則該軟件的 Index 規則無法確定。

---

# 11. `paths`

每個版本規則包含一個 `paths` Array。

```json
"paths": [
    {
        "path": ".config/example",
        "type": "config",
        "required": true
    }
]
```

每個 Path Object 包含：

```text
path
type
required
```

---

# 12. `path`

類型：

```text
string
```

路徑預設以使用者 Home Directory 為基準。

例如：

```text
.config/google-chrome
.mozilla/firefox
.vscode/extensions
```

UCSB 實際解析為：

```text
$HOME/.config/google-chrome
$HOME/.mozilla/firefox
$HOME/.vscode/extensions
```

Index 不應寫入特定使用者的絕對路徑。

錯誤：

```text
/home/bill/.config/example
```

錯誤：

```text
~/.config/example
```

正確：

```text
.config/example
```

---

# 13. `type`

類型：

```text
string
```

第一版標準類型：

```text
config
cache
extensions
```

### `config`

主要軟件配置資料。

### `cache`

可重新生成的快取資料。

### `extensions`

插件、擴展及附加組件。

未來可以增加：

```text
data
database
profile
plugin
theme
session
```

---

# 14. `required`

類型：

```text
boolean
```

表示該資料是否為必要備份資料。

```json
"required": true
```

表示重要配置。

```json
"required": false
```

表示可選資料。

如果 `required: false` 的路徑不存在，不應導致整個備份失敗。

---

# 15. 完整示例

```json
[
    {
        "name": "Google Chrome",
        "id": "google_chrome",
        "versions": [
            {
                "range": "*",
                "paths": [
                    {
                        "path": ".config/google-chrome",
                        "type": "config",
                        "required": true
                    },
                    {
                        "path": ".cache/google-chrome",
                        "type": "cache",
                        "required": false
                    }
                ]
            }
        ]
    },
    {
        "name": "Visual Studio Code",
        "id": "vscode",
        "versions": [
            {
                "range": "*",
                "paths": [
                    {
                        "path": ".config/Code",
                        "type": "config",
                        "required": true
                    },
                    {
                        "path": ".vscode/extensions",
                        "type": "extensions",
                        "required": false
                    }
                ]
            }
        ]
    },
    {
        "name": "Mozilla Firefox",
        "id": "mozilla_firefox",
        "versions": [
            {
                "range": "*",
                "paths": [
                    {
                        "path": ".mozilla/firefox",
                        "type": "config",
                        "required": true
                    }
                ]
            }
        ]
    }
]
```

---

# 16. UCSB 的工作流程

完整流程：

```text
             Package Backend
                    │
                    ↓
        Installed Software
                    │
             ┌──────┴──────┐
             ↓             ↓
        Software ID      Version
             │             │
             └──────┬──────┘
                    ↓
             Community Index
                    │
                    ↓
             Version Matching
                    │
                    ↓
              Backup Paths
                    │
                    ↓
                 Backup
```

例如：

```text
Package Database
        ↓
google-chrome
        ↓
Version = 140.0.7339.82
        ↓
Software ID = google_chrome
        ↓
Index
        ↓
匹配 >=140.0.0
        ↓
.config/google-chrome
```

---

# 17. 設計原則

UCSB Index 遵循以下分工：

```text
Package Database
    → 系統中安裝了什麼

Package Backend
    → 如何取得軟件 ID 與版本

Community Index
    → 不同版本的軟件應該備份什麼

Backup Metadata
    → 本次實際備份了什麼
```

Community Index 不應重複保存 Package Manager 已經提供的資訊。

Index 的核心功能是建立：

> 「不同軟件及其不同版本的配置備份規則」

而不是建立一份 Linux 套件資料庫。