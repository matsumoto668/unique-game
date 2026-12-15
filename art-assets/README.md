# 新月鎮日記・2D 像素素材

開啟 [素材總覽](overview.html) 可以看圖、搜尋素材 ID，以及在 25 張區域圖上測試角色移動和出入口。正式檔案都在 `pack/`，可整個資料夾交給程式組。角色、建物與地形是依照新月鎮世界設定繪製的原創像素圖。

## 檔案與數量

| 交付 | 實體 PNG | 內容 |
| --- | ---: | --- |
| `pack/characters/` | 39 | 16 張人物動畫表、16 張對話肖像、4 張動物動畫表、3 張怪物動畫表，共 1,752 個動畫圖框 |
| `pack/buildings/` | 60 | 20 種建物及設施，含日間、點燈和閉店圖。只有對應到現有玩法的狀態才由地圖或事件指定 |
| `pack/scenes/` | 434 | 216 張四季圖塊、12 張四季樹冠、4 張岸緣、17 張作物圖、130 張道具圖、8 張工具圖、19 張分鏡及 28 張場景合成圖 |
| `pack/maps/` | 26 | 全鎮導覽 1 張、第一週合併地圖 1 張、第一年分區室外 10 張、室內 14 張。每張附對應 JSON |

總計 **559 張相異實體 PNG、562 個素材 ID**。3 個不帶季節的樹種 ID 是春季檔案的別名，索引用 `alias_of` 明確標示。人物動作表與肖像分別有獨立圖檔。

- [素材索引](pack/manifest.json) 提供檔名、像素尺寸、圖框、腳底錨點、更新間隔、適用範圍與別名。
- [事件配置](pack/staging.json) 提供 41 組事件的地圖、集合點、出場素材、事件道具及可用分鏡，另有 15 筆常住或來訪角色的建議站位。故事文字及觸發規則沿用設計和遊戲程式。
- [範圍對照](COVERAGE.md) 列出第一週現況、第一年各區和資產歸屬。[設計取材](RESEARCH.md) 記錄官方資料和觀察來源。
- [檢查結果](verification.json) 使用本包最終圖檔與現有 C 原始碼核對。

## 第一週接入方式

原版視窗畫布是 **1180×784**，地圖從 **(32,170)** 開始。網頁的地圖畫布是 **832×512**，從 **(0,0)** 開始。兩端均是 **26×16 格，每格 32 像素**。地圖採左上原點，陣列為 `[y][x]`，地點坐標為 `[x,y]`，向東、向南為正。

| 現有資料或行為 | 可直接對應的資源 |
| --- | --- |
| `game.land[y][x]`、`game_tile`、網頁 `cell & 31` | [week1.json](pack/maps/week1.json) 的 `legacy_tile_ids`。基準地形與 416 個 C 初始格一致。執行時仍用實際遊戲格決定圖塊、碰撞與可移除物件 |
| 新遊戲或讀檔的玩家位置 | 直接讀現有遊戲狀態。新遊戲落在 `[15,9]`，隔天在 `[3,3]`。性別 0 / 1 對應 `actor.player_m` / `actor.player_f` |
| 目標格、店門、角色 | 保留目標格提示與原有 E 鍵選單。農舍 `[3,3]`、出貨箱 `[5,3]`、休養小屋 `[15,10]`。第一週地圖自身沒有跨圖傳送 |
| 農場北側木橋 | 只在 `land[7][11]` 已成 `BRIDGE` 時套 `bridge_repaired`。南側通鎮橋 `[11,9]` 始終存在 |
| `plots` 與作物 | 乾、濕用 `tile.soil` / `tile.wet_soil`，依地圖季節和變體取圖。疊上 `crop.<品種>.<階段>`。網頁 `cell` 目前只讀得到作物、濕、成熟，若要顯示播種、發芽、生長三階段，須額外匯出成長值。草莓的 3 晚再長保留既有遊戲規則 |
| 原版角色方向與動作 | C 讀 `Game.direction`。網頁可用 `stat(7)-stat(5)`、`stat(8)-stat(6)` 得到面向。移動或使用工具後，前端以短動畫反映結果。按鈕選中與工具真正使用分開處理 |
| 市集、家具日與雨夜 | 使用現有開市判斷、家具日及雨天欄位。夜晚 20:00 起，雨可與夜色同時疊上。第一週雨固定在第 5 天，畫面色調可隨既有時間改變 |
| 演出 | `scene.intro_office`、`intro_letter`、`intro_parallel`、`intro_train`、`intro_station` 對應 `intro_scene[]` 0–4，場景 PNG 為 500×200。男、女用 `.m`、`.f`，共用用 `.any`。封面可對工具和介面留白另做裁切 |

`week1` 的室內沿用原有農舍選單與室內小窗。若要額外展示購買家具，可使用 `farmhouse_in` 和其家具版本作為畫面素材。現在的存檔包含舊的 `Game.land` 格資料，載入後輸出要依存檔的實際格更新。

## 圖框、圖層與程式介接

### PNG

- 所有 PNG 為 8 位元每通道 RGBA。人物圖框為 **40×48**，每幀都含個別座標。用 `frames[動作][方向][格號]` 查出左上與寬高 `[x,y,w,h]`，不能把整張動畫表當單張角色圖。相鄰格有透明留白，動作用毫秒紀錄。
- 人物每格腳底錨點為 `[20,43]`。貼圖時取目標格內位置 `[16,29]` 減去錨點。建物採相同規則，使用該建物的門口錨點。第一週診所及休養小屋依佈局縮到 `0.76`，錨點跟著縮放。建物真正的佔用格與門的位置以地圖 JSON 為準。
- 地圖資產使用 32×32 原始格，畫面需要放大時採最近點取樣。網頁 Canvas 可設 `imageSmoothingEnabled=false`，CSS 同時保留 `image-rendering:pixelated`。Windows 路徑若採 WIC 解碼，可轉成預乘透明度的 BGRA 並快取，使用支援預乘透明度的合成。要保留像素邊緣，縮放繪製使用最近點取樣。
- 建議繪製順序為地面、岸緣、`floor_detail`，接著物件與角色按腳底 Y 排序。同排的遮擋層 `overhang` 在角色之上。第一週主角最後畫，讓出生點不會被比原版高的屋簷遮掉。雨、夜色及照明最後合成，文字、互動框和操作提示由介面繪製。
- 地塊變體索引由 `(13*x+7*y+x*y)%3` 選擇。水格鄰接非水格可疊 `bank.<方向>`，橋板與外框略過。這些規則寫在 `manifest.json` 的 `terrain_rules`，可直接照總覽的 Canvas 範例實作。
- 現有網頁是單一可離線 `play.html`，若仍維持這個發佈方式，應在組建時只把第一週用到的資料和 PNG 內嵌到 HTML。Windows 可用資源檔或隨遊戲附帶清單與圖檔。現有 GDI 和網頁尚未載入本包，這次交付包含圖檔、資料和獨立預覽。

### JSON

- `layers.ground` 為地形 ID 二維陣列。另三個畫面層為帶 `asset`、`cell`、可選 `state` / `scale` 的物件陣列。透明圖的高度不會改變可走格。
- `collision[y][x]` 中 0 可走、1 阻擋。版本 `variants` 使用同一座標更新 `cells`，同步替換地形與碰撞，並套用圖層的 `hide`、`add`。先套橋／擴建等長期狀態，再依遊戲天氣、節慶及潮汐套暫時狀態。重疊格以活動中的最後一筆為準。
- `interactions` 有穩定 `id`、對應 `action`、作用格 `target` 和可站位置 `approach`。分鐘採從 00:00 起累加的整數，區間採起點包含、終點排除。魚、資源、事件點是否真正可用，交給既有狀態或後續遊戲規則。
- `exits` 有本圖互動格 `cell`、目的區 `to`、目的區落點 `spawn`、面向及可選的開啟條件 `requires`。目前採按 E 進出，所以落地後不會立即觸發反向。若整合成踩格自動切換，需要走離落點或等待新的進場動作。門口的安置格、碰撞及事件格可在總覽查看。
- 施工、邀請、上游季節門檻、潮汐與住宅解鎖等條件是素材接入時要從遊戲查詢的旗標。狀態名稱、坐標與落點已給定，完成相關遊戲行為後即可使用。

## 下載或重跑

PNG 和 JSON 可獨立使用。重產需要 Python 3.10 以上和 Pillow。專案桌面環境可照下方使用已含 Pillow 的 Python。

```powershell
$assetPython = "$env:USERPROFILE/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe"
& $assetPython -B art-assets/tools/build_assets.py
& $assetPython -B art-assets/tools/make_overview.py
& $assetPython -B art-assets/tools/verify_assets.py --write-report
```

檢查讀入每張 PNG，核對尺寸、透明邊、動畫格範圍與內容、別名重複、區域路網、互動位置、版本和現有第一週格子。Windows 導覽圖用系統的微軟正黑體。若環境沒有該字型，圖上保留編號，HTML 上仍有繁體中文圖例。要輸出到全新目錄，使用 `build_assets.py --out <路徑>`。

檢查結果同時紀錄開始作業時的原始碼快照差異。最終驗收時，共享的 `game.c` 與 `game.h` 已有更新，重新從現行 C 原始碼比對初始地圖、格狀碰撞與修橋通路仍通過。另以空目錄重產，交付的 587 個圖檔及資料文件逐檔一致。

總覽另用 Chrome 驗證人物搜尋、25 張圖的選單、第一週移動與碰撞、修橋版本，以及從港口北側走到鎮河再返回。以下是本機使用的瀏覽器檢查命令。

```powershell
$env:NEWMOON_PLAYWRIGHT_MODULE = "$env:USERPROFILE/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/playwright"
$env:NEWMOON_CHROMIUM_PATH = 'C:/Program Files/Google/Chrome/Application/chrome.exe'
node art-assets/tools/verify_overview.cjs
```
