// c++17
// String table; the order must match the Text enum.
// 字串表；順序需與 Text 列舉一致。
#include "ui/i18n.h"

namespace ui {
namespace {

struct Entry {
	const char* chinese;
	const char* english;
};

const Entry ENTRIES[static_cast<int>(Text::Count)] = {
    {"最後一班燈塔列車", "The Last Lighthouse Line"},
    {"出發", "Run"},
    {"暫停", "Pause"},
    {"車頭視角", "Ride"},
    {"跟車視角", "Chase"},
    {"自由視角", "Free"},
    {"俯視", "Top"},
    {"進階", "Advanced"},
    {"弧長參數化", "Arc-length"},
    {"C2 B-spline（關閉為 C1 Catmull-Rom）", "C2 B-spline (off: C1 Catmull-Rom)"},
    {"速度", "Speed"},
    {"顯示控制點", "Show control points"},
    {"軌道長度", "Track length"},
    {"自由視角：拖曳旋轉，滾輪縮放", "Free view: drag to rotate, wheel to zoom"},
    {"自動畫質（目標 60 FPS）", "Auto quality (60 FPS target)"},
    {"畫質等級", "Quality level"},
    {"海燈", "Sea lamps"},
    {"按 E 點燈", "Press E to light"},
    {"跳到結局（展示用）", "Jump to the ending (demo)"},
    {"卡通風", "Cartoon"},
    {"寫實風", "Realistic"},
    {"ASCII 風", "ASCII"},
    {"鉛筆風", "Pencil"},
    {"劇情", "Story"},
    {"射擊", "Shooting"},
    {"你", "You"},
    {"左鍵射擊　右鍵開鏡（狙擊）　1-4 換武器　R 換彈　Esc 顯示游標",
	 "Left fire, right scope (sniper), 1-4 weapons, R reload, Esc cursor"},
    {"關卡", "Level"},
    {"高速衝刺", "Rush"},
    {"守住燈塔", "Defend the lighthouse"},
    {"過關！", "Level clear!"},
    {"燈塔", "Lighthouse"},
    {"血量", "HP"},
    {"剩餘", "Left"},
    {"擊落", "Downed"},
    {"爆頭", "Headshot"},
    {"連擊", "Streak"},
    {"點一下畫面開始瞄準", "Click the view to aim"},
    {"換一條軌道", "New track"},
    {"換彈中", "Reloading"},
    {"靜音（N）", "Mute (N)"},
    {"再玩一次", "Play again"},
    {"車速", "Speed"},
    {"依坡度自動變速", "Speed follows the slope"},
    {"防暈模式", "Motion comfort"},
    {"控制點", "Point"},
    {"位置 X Y Z", "X Y Z"},
    {"新增", "Add"},
    {"刪除", "Remove"},
    {"存檔", "Save"},
    {"讀檔", "Load"},
    {"點選並拖曳控制點；按住 Shift 調高度", "Click and drag a point; hold Shift for height"},
    {"軌道已存檔", "Track saved"},
    {"軌道已讀取", "Track loaded"},
    {"檔案操作失敗", "File operation failed"},
    {"近戰", "Melee"},
    {"前方", "AHEAD"},
    {"後方", "BEHIND"},
    {"左側", "LEFT"},
    {"右側", "RIGHT"},
    {"遊客", "Visitors"},
    {"沙灘被攻擊！", "The beach is under attack!"},
    {"多人", "Multiplayer"},
    {"開房", "Host"},
    {"加入", "Join"},
    {"離開", "Leave"},
    {"房主 IP", "Host IP"},
    {"把這個 IP 給朋友", "Give friends this IP"},
    {"車上人數", "Players"},
    {"連線中…", "Connecting…"},
    {"已加入", "Connected"},
    {"連線失敗或中斷", "Connection failed or lost"},
    {"需在同一個區域網路；防火牆詢問時請允許", "Same network only; allow it if the firewall asks"},
    {"按 空白鍵 跳躍！", "Press Space to jump!"},
    {"按 C 低頭！", "Press C to duck!"},
    {"漂亮！", "Nice jump!"},
    {"摔到了！", "Crashed!"},
    {"前方鐵軌被炸斷！", "The rails ahead are blown!"},
    {"連擊", "COMBO"},
    {"帥！", "NICE!"},
    {"超猛！", "WILD!"},
    {"停不下來！", "UNSTOPPABLE!"},
    {"空軌", "Empty track"},
    {"故障電箱", "Broken fuse box"},
    {"故障電箱（斷軌要跳）", "Broken fuse box (jump the gap)"},
    {"前方岔路！A 左 D 右", "Fork ahead! A left, D right"},
    {"按 E 修理！", "Press E to repair!"},
    {"沒修到，下個岔路再來", "Missed it. Try the next fork"},
    {"電路接上了！", "Circuit restored!"},
    {"燈塔停電！切岔路去修電路", "Power cut! Take the forks and repair the circuits"},
    {"電路故障（燈塔持續受損）", "Broken circuits (the tower is decaying)"},
};

}  // namespace

const char* translate(Text key, Language language) {
	const Entry& entry = ENTRIES[static_cast<int>(key)];
	if (language == Language::Chinese) {
		return entry.chinese;
	}
	return entry.english;
}

}  // namespace ui
