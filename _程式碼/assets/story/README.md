# story.json

[English](#english) | [繁體中文](#繁體中文)

## English

All dialogue, goals and lamp places live in `story.json`. Save it as UTF-8, rebuild (or copy it to
the `assets/story` folder beside the executable), then restart the game.

| Key | Meaning |
| --- | --- |
| `speakers` | Speaker id to display name. Portraits exist for `conductor`, `player`, `keeper` |
| `goals.lighting`, `goals.done` | Objective text under the title |
| `combat` | Shooting mode: number of levels, hero and lighthouse health, weapon stats (`interval` is seconds between uses, `magazine` rounds, `reload` seconds), enemy stats (`fromLevel` is when it first appears), win and lose text. Keep the order of the lists |
| `lampSpots` | One entry per lamp: place on the loop, 0 to 1. Add entries to add lamps |
| `opening` | Lines played when the game starts |
| `afterLamp` | Item n is played after the (n+1)-th lamp is lit |
| `ending` | Lines played when the last lamp is lit |

A line is `{"who": speaker id, "zh": Chinese, "en": English}`. If the file is broken, the game shows
the error in the dialogue box.

## 繁體中文

台詞、任務目標、海燈位置全部在 `story.json`。以 UTF-8 存檔，重新建置（或直接複製到執行檔旁的
`assets/story`），再重開遊戲。

| 欄位 | 意義 |
| --- | --- |
| `speakers` | 角色代號與顯示名稱。頭像支援 `conductor`、`player`、`keeper` |
| `goals.lighting`、`goals.done` | 標題下方的任務文字 |
| `combat` | 射擊模式：關卡數、主角與燈塔血量、武器數值（`interval` 是兩次使用間隔秒數、`magazine` 彈匣發數、`reload` 換彈秒數）、敵人數值（`fromLevel` 是第幾關出現）、勝敗台詞。清單順序不可調換 |
| `lampSpots` | 每盞燈一個值：在整圈軌道的位置，0 到 1。多填一個就多一盞燈 |
| `opening` | 開場對話 |
| `afterLamp` | 第 n 項在點亮第 n+1 盞燈後播放 |
| `ending` | 點亮最後一盞燈時播放 |

一句台詞的格式是 `{"who": 角色代號, "zh": 中文, "en": 英文}`。檔案寫壞時，遊戲會在對話框顯示錯誤原因。
