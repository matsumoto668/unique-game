# 新月鎮日記

以台灣沿海小鎮為背景的 2D 農場遊戲。玩家跟著阿嫲的信回鄉，從春季週二開始照顧農場，和鎮上的人見面，最後在隔週週一寫下日記。

## 開始試玩

用 **Godot 4.8** 匯入根目錄的 [project.godot](project.godot)，等素材匯入後按 **F6**（開啟主場景時）或 **F5**（執行專案）。開始遊戲後，先按 E 探望面前休養小屋裡的阿嫲。

| 按鍵 | 動作 |
| --- | --- |
| 方向鍵／WASD | 行走及轉向。金框顯示身前的目標格。 |
| E | 和人物或地點互動。 |
| 1–8／Q | 選工具／換種子。 |
| 空白鍵 | 使用工具。釣魚時在浮標沉下後按一下，魚回頭時按住收線。 |
| T／Shift | 等到下一個整點／向後閃避。 |
| Tab／B／Esc | 打開日記／背包／暫停或關閉目前選單。 |

春季第 3 至第 5 天 09:00–16:00 開市。週四起可帶 8 木材和 4 石料找明珠修橋。走進農舍門口按 E 可以休息，入睡時會自動存檔。Godot 版的日記另存在 `user://first_week.save`，首次遊玩請選「開始新日記」。

## 第一週來源

- 劇情、地圖及核心玩法來自 HuamHuam-Lin 的 [第一週 C 試玩版](https://github.com/matsumoto668/unique-game/commit/1a74b22)。Godot 版涵蓋第一週，動物攤保留每日品種與售價展示。
- 人物、建物、地形、分鏡及道具取自團隊的 [新月鎮原創像素素材](https://github.com/matsumoto668/unique-game/tree/49c0147/art-assets)。Godot 畫面新增市集鋪面、岸邊細節、晝夜光色、雨景與工具介面。

## 驗證

用 Godot 的命令列執行檔從專案根目錄執行以下命令。在 Windows 上可用壓縮包內檔名以 `_console.exe` 結尾的執行檔代替 `godot`。

```powershell
godot --headless --path . --editor --import
godot --headless --path . --script res://tests/first_week.gd
godot --headless --path . --script res://tests/playthrough.gd
```

第一套測試涵蓋第一週的作物、出貨、市集時段、修橋、戰鬥、釣魚與存檔；第二套透過主場景驗證開場、鍵盤操作、睡覺、繼續日記與結尾。
