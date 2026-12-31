/*
 * Câu Cá Vạn Cân - GBA Homebrew (Bản nâng cấp)
 * - Cá có HP rõ ràng
 * - Điếu pháp có sát thương
 * - Nhiều điếu pháp: Thục Đạo Sơn, Lục Mạc Thần Điếu, Hắc Long Thập Bát Điếu...
 * - Mỗi điếu pháp có nhiều chiêu thức
 * - Hiệu ứng mô phỏng bằng thông báo + thay đổi HP/thanh lực mạnh
 *
 * Lưu ý: GBA không thể làm hiệu ứng hình ảnh giống phim.
 * Tác giả: Grok (xAI) - 2026
 */

#include <gba_console.h>
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 240
#define SCREEN_H 160

enum GameState {
    STATE_TITLE,
    STATE_MENU,
    STATE_FISHING,
    STATE_REELING,
    STATE_RESULT,
    STATE_UPGRADE,
    STATE_SKILL,
    STATE_SELL,
    STATE_SELECT_SKILL   // Chọn điếu pháp trước khi câu
};

// ===================== CÁ =====================
typedef struct {
    const char* name;
    int min_weight;
    int max_weight;
    int base_hp;          // HP cơ bản
    int base_value;
    int difficulty;       // ảnh hưởng thanh lực
    int rarity;
} FishType;

FishType fish_list[] = {
    {"Ca Ro",        5,   25,   80,   40,  2,  85},
    {"Ca Chep",     20,   70,  140,   90,  3,  65},
    {"Ca Loc",      50,  150,  220,  180,  4,  45},
    {"Ca Tre",      90,  250,  350,  300,  5,  30},
    {"Ca Map Nho", 180,  450,  550,  600,  7,  15},
    {"Thuy Quai",  400, 1200,  999, 1500,  9,   5},
};

#define NUM_FISH (sizeof(fish_list)/sizeof(FishType))

// ===================== ĐIẾU PHÁP / CHIÊU =====================
typedef struct {
    const char* name;         // Tên chiêu
    int damage;               // Sát thương cơ bản
    int tension_effect;       // Ảnh hưởng thanh lực (+ làm căng hơn, - làm dễ hơn)
    int cooldown;             // Số frame hồi chiêu
} Move;

typedef struct {
    const char* name;         // Tên điếu pháp
    const char* desc;
    int cost;                 // Vàng để mở
    int unlocked;
    int level;                // 0 ~ 3
    Move moves[4];            // Tối đa 4 chiêu
    int num_moves;
} Dieuphap;

// Dữ liệu điếu pháp (mô phỏng theo phim)
Dieuphap skills[] = {
    // 0. Thập Bát Điếu (cơ bản)
    {
        "Thap Bat Dieu", "Bo chiêu cơ bản", 150, 1, 0,
        {
            {"Mot Kich", 18, 0, 40},
            {"Lien Kich", 28, 5, 55},
            {"Bao Kich", 45, 10, 80},
            {"Thap Bat Toan Luc", 70, 15, 120}
        }, 4
    },
    // 1. Cửu Điếu Độc Cô
    {
        "Cuu Dieu Doc Co", "Giam kho + sat thuong", 300, 0, 0,
        {
            {"Doc Co Nhat Kich", 25, -8, 45},
            {"Doc Co Lien Hoan", 40, -5, 60},
            {"Cuu Dieu Toan Luc", 65, 0, 90},
            {"Doc Co Tuyet", 95, 5, 130}
        }, 4
    },
    // 2. Thái Cực Câu
    {
        "Thai Cuc Cau", "Tang luc keo manh", 450, 0, 0,
        {
            {"Thai Cuc Khai", 22, 8, 40},
            {"Thai Cuc Chuyen", 38, 12, 55},
            {"Thai Cuc Bao", 60, 18, 85},
            {"Thai Cuc Cuc Han", 90, 25, 140}
        }, 4
    },
    // 3. Thục Đạo Sơn Điếu Pháp
    {
        "Thuc Dao Son", "Chiêu mạnh, kho dung", 600, 0, 0,
        {
            {"Son Phong Nhat Kich", 35, 10, 50},
            {"Dao Son Lien Kich", 55, 15, 70},
            {"Thuc Dao Bao Phat", 85, 20, 100},
            {"Dao Son Tuyet Ky", 130, 30, 160}
        }, 4
    },
    // 4. Lục Mạc Thần Điếu
    {
        "Luc Mac Than Dieu", "Chiêu thần bí, sat thuong cao", 800, 0, 0,
        {
            {"Luc Mac Khai", 40, 5, 55},
            {"Than Dieu Lien", 65, 10, 75},
            {"Luc Mac Bao", 100, 15, 110},
            {"Than Dieu Tuyet", 160, 25, 170}
        }, 4
    },
    // 5. Hắc Long Thập Bát Điếu
    {
        "Hac Long Thap Bat", "Chiêu tối thượng", 1200, 0, 0,
        {
            {"Hac Long Nhat Thuc", 50, 12, 60},
            {"Hac Long Bat Kich", 80, 18, 85},
            {"Thap Bat Hac Long", 120, 25, 120},
            {"Hac Long Tuyet The", 200, 35, 180}
        }, 4
    },
};

#define NUM_SKILLS (sizeof(skills)/sizeof(Dieuphap))

// ===================== NGƯỜI CHƠI =====================
typedef struct {
    int gold;
    int rod_level;
    int line_level;
    int bait_level;
    int current_area;
    int fish_caught;
    int total_weight;
    int selected_skill;   // Điếu pháp đang chọn
    int selected_move;    // Chiêu đang chọn trong điếu pháp
} Player;

Player player;
enum GameState state = STATE_TITLE;

// Biến combat
int tension = 50;
int tension_safe_min = 30;
int tension_safe_max = 70;
int fish_hp = 100;
int fish_max_hp = 100;
int current_fish_idx = -1;
int current_weight = 0;
int bite_timer = 0;
int result_timer = 0;
int message_timer = 0;
int skill_cooldown = 0;
char message[80];

// ===================== TIỆN ÍCH =====================
void clear_screen() {
    u16* vram = (u16*)0x06000000;
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) vram[i] = RGB5(0, 0, 0);
}

void draw_rect(int x, int y, int w, int h, u16 color) {
    u16* vram = (u16*)0x06000000;
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            int px = x + i, py = y + j;
            if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H)
                vram[py * SCREEN_W + px] = color;
        }
    }
}

void set_message(const char* msg) {
    strncpy(message, msg, 79);
    message[79] = 0;
    message_timer = 100;
}

// ===================== LOGIC =====================
void init_player() {
    player.gold = 200;
    player.rod_level = 1;
    player.line_level = 1;
    player.bait_level = 1;
    player.current_area = 0;
    player.fish_caught = 0;
    player.total_weight = 0;
    player.selected_skill = 0;
    player.selected_move = 0;
    skills[0].unlocked = 1; // Mở sẵn Thập Bát Điếu
}

int get_bite_chance() {
    int base = 22 + player.bait_level * 7;
    if (base > 88) base = 88;
    return base;
}

int choose_fish() {
    int roll = rand() % 100;
    int area_bonus = player.current_area * 12;
    int best = 0;
    int best_score = -1;

    for (int i = 0; i < NUM_FISH; i++) {
        int score = fish_list[i].rarity + area_bonus;
        if (roll < score && score > best_score) {
            best_score = score;
            best = i;
        }
    }
    if (player.current_area == 0 && best > 2) best = rand() % 3;
    if (player.current_area == 1 && best > 4) best = 2 + rand() % 3;
    return best;
}

void start_fishing() {
    state = STATE_FISHING;
    bite_timer = 50 + rand() % 100;
    current_fish_idx = -1;
    skill_cooldown = 0;
    set_message("Dang cho ca can...");
}

void on_bite() {
    current_fish_idx = choose_fish();
    current_weight = fish_list[current_fish_idx].min_weight +
                     rand() % (fish_list[current_fish_idx].max_weight - fish_list[current_fish_idx].min_weight + 1);

    // HP cá = base_hp + weight bonus
    fish_max_hp = fish_list[current_fish_idx].base_hp + current_weight / 3;
    fish_hp = fish_max_hp;

    int diff = fish_list[current_fish_idx].difficulty;
    tension_safe_min = 28 + diff * 2;
    tension_safe_max = 72 - diff * 2;
    if (tension_safe_max - tension_safe_min < 18) {
        tension_safe_min = 35;
        tension_safe_max = 65;
    }

    tension = 50;
    state = STATE_REELING;
    set_message("CA CAN ROI! Giu A keo | B dung chieu");
}

void use_skill_move() {
    if (skill_cooldown > 0) {
        set_message("Chieu dang hoi!");
        return;
    }
    if (!skills[player.selected_skill].unlocked) {
        set_message("Chua mo dieu phap nay!");
        return;
    }

    Dieuphap* dp = &skills[player.selected_skill];
    int mv = player.selected_move;
    if (mv >= dp->num_moves) mv = 0;

    Move* m = &dp->moves[mv];

    // Tính sát thương (có cộng level điếu pháp + cần câu)
    int dmg = m->damage + (dp->level * 8) + (player.rod_level * 3);
    fish_hp -= dmg;

    // Ảnh hưởng thanh lực
    tension += m->tension_effect;
    if (tension < 0) tension = 0;
    if (tension > 100) tension = 100;

    skill_cooldown = m->cooldown;

    char buf[80];
    sprintf(buf, "%s! -%d HP", m->name, dmg);
    set_message(buf);
}

void update_reeling() {
    u16 keys = keysHeld();
    u16 down = keysDown();

    if (skill_cooldown > 0) skill_cooldown--;

    // Giữ A = kéo thường
    if (keys & KEY_A) {
        tension += 1 + player.rod_level / 3;
        fish_hp -= 1 + player.rod_level / 4;
    } else {
        tension -= 1;
    }

    // B = dùng chiêu đang chọn
    if (down & KEY_B) {
        use_skill_move();
    }

    // L/R đổi chiêu trong điếu pháp đang chọn
    if (down & KEY_L) {
        player.selected_move--;
        if (player.selected_move < 0) player.selected_move = skills[player.selected_skill].num_moves - 1;
    }
    if (down & KEY_R) {
        player.selected_move++;
        if (player.selected_move >= skills[player.selected_skill].num_moves)
            player.selected_move = 0;
    }

    // Cá giãy ngẫu nhiên
    if (rand() % 28 == 0) {
        tension += (rand() % 17) - 6;
    }

    if (tension < 0) tension = 0;
    if (tension > 100) tension = 100;

    // Đứt dây
    if (tension >= 96 || tension <= 4) {
        state = STATE_RESULT;
        result_timer = 90;
        set_message("Dut day! Ca thoat mat...");
        current_fish_idx = -1;
        return;
    }

    // Câu được
    if (fish_hp <= 0) {
        state = STATE_RESULT;
        result_timer = 120;
        player.fish_caught++;
        player.total_weight += current_weight;
        char buf[80];
        sprintf(buf, "Cau duoc %s (%d can)!", fish_list[current_fish_idx].name, current_weight);
        set_message(buf);
    }
}

void sell_all() {
    if (player.fish_caught <= 0) {
        set_message("Khong co ca de ban!");
        return;
    }
    int earn = player.total_weight * 2 + player.fish_caught * 25;
    player.gold += earn;
    char buf[64];
    sprintf(buf, "Ban duoc %d vang!", earn);
    set_message(buf);
    player.fish_caught = 0;
    player.total_weight = 0;
}

// ===================== VẼ =====================
void draw_hud() {
    char buf[56];
    sprintf(buf, "Vang:%d Can:%d Day:%d Moi:%d", player.gold, player.rod_level, player.line_level, player.bait_level);
    iprintf("\x1b[1;1H%s", buf);

    const char* area[] = {"Nong", "Trung", "Sau"};
    sprintf(buf, "Vung:%s Ca:%d", area[player.current_area], player.fish_caught);
    iprintf("\x1b[2;1H%s", buf);
}

void draw_title() {
    clear_screen();
    draw_rect(15, 25, 210, 45, RGB5(0, 12, 22));
    iprintf("\x1b[5;6H=== CAU CA VAN CAN ===");
    iprintf("\x1b[7;8HGBA - Ban Nang Cap");
    iprintf("\x1b[11;5HNhan START de bat dau");
    iprintf("\x1b[14;3HDieu phap + HP ca + Sat thuong");
}

void draw_reeling() {
    clear_screen();
    draw_hud();

    // Thanh lực
    draw_rect(20, 42, 200, 14, RGB5(4, 4, 4));
    int safe_x = 20 + tension_safe_min * 2;
    int safe_w = (tension_safe_max - tension_safe_min) * 2;
    draw_rect(safe_x, 42, safe_w, 14, RGB5(0, 18, 0));
    int bar_x = 20 + tension * 2;
    draw_rect(bar_x - 3, 40, 6, 18, RGB5(31, 0, 0));

    // HP cá
    draw_rect(20, 68, 200, 12, RGB5(4, 4, 4));
    int hp_w = (fish_hp * 200) / fish_max_hp;
    if (hp_w < 0) hp_w = 0;
    if (hp_w > 200) hp_w = 200;
    draw_rect(20, 68, hp_w, 12, RGB5(0, 18, 28));

    if (current_fish_idx >= 0) {
        char buf[64];
        sprintf(buf, "%s %dcan HP:%d/%d", fish_list[current_fish_idx].name, current_weight, fish_hp, fish_max_hp);
        iprintf("\x1b[11;2H%s", buf);
    }

    // Hiển thị điếu pháp + chiêu đang chọn
    Dieuphap* dp = &skills[player.selected_skill];
    char buf[70];
    sprintf(buf, "DP: %s", dp->name);
    iprintf("\x1b[13;1H%s", buf);
    sprintf(buf, "Chieu: %s (%d)", dp->moves[player.selected_move].name, dp->moves[player.selected_move].damage);
    iprintf("\x1b[14;1H%s", buf);

    if (skill_cooldown > 0) {
        sprintf(buf, "Hoi chieu: %d", skill_cooldown);
        iprintf("\x1b[15;1H%s", buf);
    } else {
        iprintf("\x1b[15;1HB: Dung chieu | L/R: Doi chieu");
    }

    if (message_timer > 0) {
        iprintf("\x1b[17;1H%s", message);
        message_timer--;
    }
}

void draw_skill_menu() {
    clear_screen();
    draw_hud();
    iprintf("\x1b[3;6H=== DIEU PHAP ===");

    for (int i = 0; i < NUM_SKILLS; i++) {
        char status[20];
        if (skills[i].unlocked)
            sprintf(status, "Lv%d", skills[i].level + 1);
        else
            sprintf(status, "%dv", skills[i].cost);

        char mark = (i == player.selected_skill) ? '>' : ' ';
        iprintf("\x1b[%d;1H%c%d.%s (%s)", 5 + i, mark, i + 1, skills[i].name, status);
    }
    iprintf("\x1b[13;1HLen/Xuong chon | A mo/nang | START thoat");
    if (message_timer > 0) {
        iprintf("\x1b[15;1H%s", message);
        message_timer--;
    }
}

// ===================== INPUT =====================
void handle_input() {
    scanKeys();
    u16 keys = keysDown();
    u16 held = keysHeld();

    if (message_timer > 0 && state != STATE_REELING) message_timer--;

    switch (state) {
        case STATE_TITLE:
            if (keys & KEY_START) state = STATE_MENU;
            break;

        case STATE_MENU:
            if (keys & KEY_A) start_fishing();
            if (keys & KEY_B) state = STATE_UPGRADE;
            if (keys & KEY_L) state = STATE_SKILL;
            if (keys & KEY_R) {
                sell_all();
                state = STATE_SELL;
                result_timer = 90;
            }
            if (keys & KEY_SELECT) {
                if (player.line_level >= 3 && player.current_area < 2) {
                    player.current_area++;
                    set_message("Chuyen vung nuoc!");
                } else {
                    set_message("Can Day Lv3+ de doi vung");
                }
            }
            break;

        case STATE_FISHING:
            if (keys & KEY_B) {
                state = STATE_MENU;
                set_message("Huy cau");
            }
            bite_timer--;
            if (bite_timer <= 0) {
                if (rand() % 100 < get_bite_chance()) on_bite();
                else {
                    bite_timer = 35 + rand() % 70;
                    set_message("Ca khong can...");
                }
            }
            break;

        case STATE_REELING:
            update_reeling();
            break;

        case STATE_RESULT:
        case STATE_SELL:
            result_timer--;
            if (result_timer <= 0 || (keys & KEY_A)) state = STATE_MENU;
            break;

        case STATE_UPGRADE:
            if (keys & KEY_START) state = STATE_MENU;
            if (keys & KEY_A) {
                int cost = 50 * player.rod_level;
                if (player.gold >= cost && player.rod_level < 10) {
                    player.gold -= cost;
                    player.rod_level++;
                    set_message("Nang Can thanh cong!");
                } else set_message("Khong du vang / max");
            }
            if (keys & KEY_B) {
                int cost = 60 * player.line_level;
                if (player.gold >= cost && player.line_level < 10) {
                    player.gold -= cost;
                    player.line_level++;
                    set_message("Nang Day thanh cong!");
                } else set_message("Khong du vang / max");
            }
            if (keys & KEY_L) {
                int cost = 45 * player.bait_level;
                if (player.gold >= cost && player.bait_level < 10) {
                    player.gold -= cost;
                    player.bait_level++;
                    set_message("Nang Moi thanh cong!");
                } else set_message("Khong du vang / max");
            }
            if (keys & KEY_R) {
                if (player.gold >= 350 && player.current_area < 2) {
                    player.gold -= 350;
                    player.current_area = 2;
                    set_message("Mo khoa vung Sau!");
                } else set_message("Can 350 vang");
            }
            break;

        case STATE_SKILL:
            // Chọn điếu pháp bằng Up/Down (hoặc L/R)
            if (keys & KEY_UP || keys & KEY_L) {
                player.selected_skill--;
                if (player.selected_skill < 0) player.selected_skill = NUM_SKILLS - 1;
            }
            if (keys & KEY_DOWN || keys & KEY_R) {
                player.selected_skill++;
                if (player.selected_skill >= NUM_SKILLS) player.selected_skill = 0;
            }
            // A = mở hoặc nâng cấp
            if (keys & KEY_A) {
                Dieuphap* dp = &skills[player.selected_skill];
                if (!dp->unlocked) {
                    if (player.gold >= dp->cost) {
                        player.gold -= dp->cost;
                        dp->unlocked = 1;
                        set_message("Mo dieu phap thanh cong!");
                    } else set_message("Khong du vang!");
                } else if (dp->level < 3) {
                    int up_cost = dp->cost / 2 * (dp->level + 1);
                    if (player.gold >= up_cost) {
                        player.gold -= up_cost;
                        dp->level++;
                        set_message("Nang cap dieu phap!");
                    } else set_message("Khong du vang nang!");
                } else {
                    set_message("Da max level!");
                }
            }
            if (keys & KEY_START) state = STATE_MENU;
            break;

        default: break;
    }
}

// ===================== MAIN =====================
int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);
    consoleDemoInit();
    REG_DISPCNT = MODE_3 | BG2_ENABLE;

    init_player();
    srand(12345);

    while (1) {
        VBlankIntrWait();
        handle_input();

        switch (state) {
            case STATE_TITLE:
                draw_title();
                break;
            case STATE_MENU:
                clear_screen();
                draw_hud();
                iprintf("\x1b[5;7H=== MENU ===");
                iprintf("\x1b[7;3HA: Di cau");
                iprintf("\x1b[8;3HB: Nang cap");
                iprintf("\x1b[9;3HL: Dieu phap");
                iprintf("\x1b[10;3HR: Ban ca");
                iprintf("\x1b[11;3HSELECT: Doi vung");
                if (message_timer > 0) iprintf("\x1b[14;1H%s", message);
                break;
            case STATE_FISHING:
                clear_screen();
                draw_hud();
                draw_rect(0, 85, 240, 75, RGB5(0, 9, 18));
                iprintf("\x1b[10;6HDang cau... Cho ca can");
                iprintf("\x1b[12;8H(B de huy)");
                if (message_timer > 0) iprintf("\x1b[15;1H%s", message);
                break;
            case STATE_REELING:
                draw_reeling();
                break;
            case STATE_RESULT:
            case STATE_SELL:
                clear_screen();
                draw_hud();
                iprintf("\x1b[8;3H%s", message);
                iprintf("\x1b[12;6HNhan A de tiep tuc");
                break;
            case STATE_UPGRADE:
                clear_screen();
                draw_hud();
                iprintf("\x1b[4;7H=== NANG CAP ===");
                iprintf("\x1b[6;2H1.Can (Lv%d) %dv", player.rod_level, 50 * player.rod_level);
                iprintf("\x1b[7;2H2.Day (Lv%d) %dv", player.line_level, 60 * player.line_level);
                iprintf("\x1b[8;2H3.Moi (Lv%d) %dv", player.bait_level, 45 * player.bait_level);
                iprintf("\x1b[9;2H4.Mo vung Sau 350v");
                iprintf("\x1b[12;2HA/B/L/R chon | START thoat");
                if (message_timer > 0) iprintf("\x1b[15;1H%s", message);
                break;
            case STATE_SKILL:
                draw_skill_menu();
                break;
            default: break;
        }
    }
    return 0;
}
