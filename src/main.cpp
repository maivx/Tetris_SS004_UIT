#include <iostream>
#include <conio.h>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <string>
#include <windows.h>
#include <fstream>
#include <algorithm>
#include <iomanip>
#include "SoundManager.h"
using namespace std;
#define H 20
#define W 15
#define SCR_W 90
#define SCR_H (H + 5)

const int SPEED_STEP = 40;   // moi level giam bay nhieu ms
const int SPEED_MIN  = 80;   // toc do nhanh nhat
const DWORD MATCH_MS = 5 * 60 * 1000;      // tran 2 nguoi toi da 5 phut
int baseSpeed = 500;         // toc do goc theo do kho (ms)
int highScore = 0;
string modeName = "Thuong";

SoundManager sound;

HANDLE hOut;
CHAR_INFO buf[SCR_H * SCR_W];
CHAR_INFO shown[SCR_H * SCR_W];   // noi dung dang hien tren man hinh (de chi ve phan thay doi)
bool shownValid = false;          // false = phai ve lai toan bo
// ===================== LOP CHA =====================
class Blocks {
protected:
    char shape[4][4];
    void load(const char* s) {               // nap 16 ky tu vao shape
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                shape[i][j] = s[i*4 + j];
    }
public:
    Blocks() { load("                "); }
    virtual ~Blocks() {}

    char at(int i, int j) const { return shape[i][j]; }

    virtual void rotate() {                  // xoay mac dinh 90 do
        char tmp[4][4];
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                tmp[j][3-i] = shape[i][j];
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                shape[i][j] = tmp[i][j];
    }
    virtual Blocks* clone() const = 0;       // de thu xoay tren ban sao
};

// ===================== KHOI 2 TRANG THAI (I, S, Z) =====================
class TwoState : public Blocks {
protected:
    const char *a, *b;
    bool first;
public:
    TwoState(const char* s1, const char* s2) : a(s1), b(s2), first(true) { load(a); }
    void rotate() override {                 // doi qua lai giua 2 dang
        first = !first;
        load(first ? a : b);
    }
};

class IBlock : public TwoState {
public:
    IBlock() : TwoState(" I   I   I   I  ", "    IIII        ") {}
    Blocks* clone() const override { return new IBlock(*this); }
};

class SBlock : public TwoState {
public:
    SBlock() : TwoState("     SS SS      ", "S   SS   S      ") {}
    Blocks* clone() const override { return new SBlock(*this); }
};

class ZBlock : public TwoState {
public:
    ZBlock() : TwoState("    ZZ   ZZ     ", " Z  ZZ  Z       ") {}
    Blocks* clone() const override { return new ZBlock(*this); }
};

// ===================== KHOI O: KHONG XOAY =====================
class OBlock : public Blocks {
public:
    OBlock() { load("     OO  OO     "); }
    void rotate() override {}                // khoi O xoay khong doi
    Blocks* clone() const override { return new OBlock(*this); }
};

// ===================== KHOI XOAY 4 HUONG (T, J, L) =====================
class TBlock : public Blocks {
public:
    TBlock() { load("     T  TTT     "); }
    Blocks* clone() const override { return new TBlock(*this); }
};

class JBlock : public Blocks {
public:
    JBlock() { load("    J   JJJ     "); }
    Blocks* clone() const override { return new JBlock(*this); }
};

class LBlock : public Blocks {
public:
    LBlock() { load("      L LLL     "); }
    Blocks* clone() const override { return new LBlock(*this); }
};

// ===================== DAY KHOI CHUNG =====================
// Moi phan tu = loai*2 + (1 neu khoi I sinh ra nam ngang)
struct Seq {
    vector<int> v;
    int at(int i){
        while ((int)v.size() <= i)
            v.push_back((rand() % 7) * 2 + rand() % 2);
        return v[i];
    }
};
Seq seq;

// Tao khoi tu ma trong day (loai*2 + huong cua khoi I)
Blocks* makeBlock(int code){
    int t = code / 2;
    Blocks* b;
    switch (t) {
        case 0: b = new IBlock(); break;
        case 1: b = new OBlock(); break;
        case 2: b = new TBlock(); break;
        case 3: b = new SBlock(); break;
        case 4: b = new ZBlock(); break;
        case 5: b = new JBlock(); break;
        default: b = new LBlock(); break;
    }
    if (t == 0 && (code % 2)) b->rotate();   // khoi I: dung hoac ngang
    return b;
}

// ===================== NGUOI CHOI =====================
class Player {
public:
    char board[H][W];
    Blocks* cur;
    int x, y, seqIdx;
    int score, level, lines, baseSpeed, speed;
    bool alive;
    DWORD lastDrop;
    int combo;                               // so lan xoa hang lien tiep (-1 = chua co)

    Player() : cur(NULL), x(0), y(0), seqIdx(0), score(0), level(1), lines(0),
               baseSpeed(500), speed(500), alive(true), lastDrop(0), combo(-1) {}
    ~Player() { delete cur; }
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    void updateSpeed(){
        speed = baseSpeed - (level - 1) * SPEED_STEP;
        if (speed < SPEED_MIN) speed = SPEED_MIN;
    }

    void reset(int base, Seq& s){
        for (int i = 0; i < H; i++)
            for (int j = 0; j < W; j++)
                board[i][j] = (i == 0 || i == H-1 || j == 0 || j == W-1) ? '#' : ' ';
        score = 0; level = 1; lines = 0; combo = -1;
        baseSpeed = base;
        updateSpeed();
        seqIdx = 0;
        alive = true;
        spawn(s);
        lastDrop = GetTickCount();
    }

    void spawn(Seq& s){
        delete cur;
        cur = makeBlock(s.at(seqIdx++));
        x = 5; y = 1;
    }

    bool fits(const Blocks& blk, int nx, int ny) const {
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                if (blk.at(i, j) != ' ') {
                    int xt = nx + j;
                    int yt = ny + i;
                    if (xt < 1 || xt >= W-1 || yt >= H-1) return false;
                    if (board[yt][xt] != ' ') return false;
                }
        return true;
    }

    bool canMove(int dx, int dy) const { return fits(*cur, x + dx, y + dy); }
    // dong y ma khoi se cham khi tha thang xuong
    int ghostY() const {
        int gy = y;
        while (fits(*cur, x, gy + 1)) gy++;
        return gy;
    }
    void tryRotate(){
        int kicks[5] = {0, 1, -1, 2, -2};
        for (int k = 0; k < 5; k++){
            Blocks* t = cur->clone();
            t->rotate();                     // da hinh: xoay theo loai khoi
            if (fits(*t, x + kicks[k], y)){
                delete cur;
                cur = t;
                x += kicks[k];
                return;
            }
            delete t;
        }
    }

    // xoa cac hang day, tra ve so hang xoa duoc
    int removeLine(){
        int cleared = 0;
        int i = H - 2;
        while (i >= 1){
            bool full = true;
            for (int j = 1; j < W - 1; j++)
                if (board[i][j] == ' '){ full = false; break; }

            if (full){
                for (int k = i; k > 1; k--)
                    for (int j = 1; j < W - 1; j++)
                        board[k][j] = board[k-1][j];
                for (int j = 1; j < W - 1; j++)
                    board[1][j] = ' ';
                cleared++;
            }
            else i--;
        }
        return cleared;
    }

    // 1/2/3/4 hang = 100/300/500/800 diem, nhan voi level
    void addScore(int cleared){
        static const int pts[5] = {0, 100, 300, 500, 800};
        if (cleared < 1 || cleared > 4) return;
        score += pts[cleared] * level;
        lines += cleared;
        level = lines / 10 + 1;              // moi 10 hang len 1 cap
        updateSpeed();
    }

    // dat khoi len ban, an diem, sinh khoi moi; khoi moi khong con cho -> thua
    void lock(Seq& s){
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                if (cur->at(i, j) != ' ')
                    board[y+i][x+j] = cur->at(i, j);
        int cleared = removeLine();
        if (cleared > 0){
            combo++;
            addScore(cleared);
            if (combo > 0) score += 50 * combo * level;   // thuong chuoi xoa lien tiep
        } else combo = -1;
        spawn(s);
        if (!canMove(0, 0)) alive = false;
    }

    void left()  { if (alive && canMove(-1, 0)) x--; }
    void right() { if (alive && canMove( 1, 0)) x++; }
    void soft()  { if (alive && canMove( 0, 1)) y++; }
    void rot()   { if (alive) tryRotate(); }
    void hard(Seq& s){
        if (!alive) return;
        while (canMove(0, 1)) y++;
        lock(s);
        lastDrop = GetTickCount();
    }

    // trong luc theo thoi gian; tra ve true neu co thay doi
    bool tick(DWORD now, Seq& s){
        if (!alive || (int)(now - lastDrop) < speed) return false;   // so sanh co dau
        lastDrop = now;
        if (canMove(0, 1)) y++;
        else lock(s);
        return true;
    }
};

Player pl[2];
// ===================== PHIM DIEU KHIEN =====================
enum { A_LEFT, A_RIGHT, A_ROTATE, A_SOFT, A_HARD, A_QUIT, A_PAUSE, A_COUNT };

int keyMap[2][A_COUNT] = {
    { 'A', 'D', 'W', 'X', VK_SPACE, 'Q', 'P' },                          // nguoi 1 / classic
    { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_RETURN, VK_OEM_2, 0 }        // nguoi 2
};
bool  keyDown[2][A_COUNT];
DWORD keyNext[2][A_COUNT];

bool isPressed(int vk){
    return vk != 0 && (GetAsyncKeyState(vk) & 0x8000) != 0;
}

void resetKeys(){
    for (int i = 0; i < 2; i++)
        for (int a = 0; a < A_COUNT; a++){
            keyDown[i][a] = isPressed(keyMap[i][a]);   // phim dang giu luc bat dau thi bo qua
            keyNext[i][a] = 0;
        }
}

const DWORD DAS_MS = 130;                    // giu phim: cho bao lau truoc khi bat dau lap
const DWORD ARR_MS = 35;                     // giu phim: nhip lap muot, khong don buoc

bool keyHit(int pi, int a, bool repeat, DWORD now){
    int vk = keyMap[pi][a];
    if (vk == 0) return false;

    bool pr = (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (!pr){
        keyDown[pi][a] = false;
        return false;
    }
    if (!keyDown[pi][a]){
        keyDown[pi][a] = true;
        keyNext[pi][a] = now + DAS_MS;
        return true;
    }
    if (repeat && (int)(now - keyNext[pi][a]) >= 0){
        keyNext[pi][a] = now + ARR_MS;
        return true;
    }
    return false;
}

// Bat do phan giai timer 1ms de Sleep chinh xac hon (khong can them thu vien)
typedef UINT (WINAPI *TimePeriodFn)(UINT);
void setTimerResolution(bool on){
    static HMODULE wm = LoadLibraryA("winmm.dll");
    if (!wm) return;
    TimePeriodFn fn = (TimePeriodFn)GetProcAddress(wm, on ? "timeBeginPeriod" : "timeEndPeriod");
    if (fn) fn(1);
}

// ===================== CAI DAT =====================
struct Settings {
    int sfxVol;      // am luong hieu ung 0..10
    int musicVol;    // am luong nhac nen 0..10
    int theme;       // kieu o: 0 = "[ ]", 1 = o dac, 2 = "( )"
    bool ghost;      // bong mo vi tri dat
};
Settings cfg = { 7, 5, 0, true };

const int defaultKeys[2][A_COUNT] = {
    { 'A', 'D', 'W', 'X', VK_SPACE, 'Q', 'P' },
    { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_RETURN, VK_OEM_2, 0 }
};
const char* SETTINGS_FILE = "settings.txt";

void resetSettings(){
    cfg.sfxVol = 7; cfg.musicVol = 5; cfg.theme = 0; cfg.ghost = true;
    memcpy(keyMap, defaultKeys, sizeof(keyMap));
}

void saveSettings(){
    ofstream f(SETTINGS_FILE);
    if (!f) return;
    f << cfg.sfxVol << " " << cfg.musicVol << " " << cfg.theme << " " << (cfg.ghost ? 1 : 0) << "\n";
    for (int i = 0; i < 2; i++){
        for (int a = 0; a < A_COUNT; a++) f << keyMap[i][a] << " ";
        f << "\n";
    }
}

// Doc cai dat; file hong hoac khong hop le thi dung mac dinh
void loadSettings(){
    resetSettings();
    ifstream f(SETTINGS_FILE);
    if (!f) return;
    int s, m, t, g;
    if (!(f >> s >> m >> t >> g)) return;
    int k[2][A_COUNT];
    for (int i = 0; i < 2; i++)
        for (int a = 0; a < A_COUNT; a++)
            if (!(f >> k[i][a])) return;
    if (s < 0 || s > 10 || m < 0 || m > 10 || t < 0 || t > 2) return;

    for (int i = 0; i < 2; i++)                  // phim phai hop le va khong trung nhau
        for (int a = 0; a < A_COUNT; a++){
            if (i == 1 && a == A_PAUSE){ k[i][a] = 0; continue; }
            if (k[i][a] <= 0 || k[i][a] > 254) return;
            for (int j = 0; j <= i; j++)
                for (int b = 0; b < A_COUNT; b++){
                    if (j == 1 && b == A_PAUSE) continue;
                    if (j == i && b >= a) break;
                    if (k[j][b] == k[i][a]) return;
                }
        }

    cfg.sfxVol = s; cfg.musicVol = m; cfg.theme = t; cfg.ghost = (g != 0);
    memcpy(keyMap, k, sizeof(k));
}

// ky tu 2 ben cua mot o theo kieu giao dien
void cellChars(char& l, char& r){
    if (cfg.theme == 1){ l = ' '; r = ' '; }
    else if (cfg.theme == 2){ l = '('; r = ')'; }
    else { l = '['; r = ']'; }
}

const char* themeName(int t){
    return t == 1 ? "Dac (khong vien)" : (t == 2 ? "( ) tron" : "[ ] vuong, vien den");
}

// ten phim de hien thi
string keyName(int vk){
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return string(1, (char)vk);
    switch (vk){
        case VK_SPACE:  return "Space";
        case VK_RETURN: return "Enter";
        case VK_LEFT:   return "Trai";
        case VK_RIGHT:  return "Phai";
        case VK_UP:     return "Len";
        case VK_DOWN:   return "Xuong";
        case VK_OEM_2:  return "/";
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num" + to_string(vk - VK_NUMPAD0);
    return "Phim" + to_string(vk);
}

// dong huong dan phim cua mot nguoi
string keyHelp(int pi, bool classic){
    string s = keyName(keyMap[pi][A_LEFT]) + "/" + keyName(keyMap[pi][A_RIGHT]) + " di chuyen | "
             + keyName(keyMap[pi][A_ROTATE]) + " xoay | "
             + keyName(keyMap[pi][A_SOFT]) + " tha cham | "
             + keyName(keyMap[pi][A_HARD]) + " tha nhanh | ";
    if (classic) s += keyName(keyMap[pi][A_PAUSE]) + " tam dung | " + keyName(keyMap[pi][A_QUIT]) + " ve menu";
    else         s += keyName(keyMap[pi][A_QUIT]) + " dau hang";
    return s;
}

// ===================== [RESIZE] XU LY DOI KICH THUOC CUA SO =====================
// Xoa sach man hinh console (nhanh hon system("cls"), khong goi cmd)
void clearScreen(){
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(hOut, &csbi)){ system("cls"); return; }
    DWORD cells = (DWORD)csbi.dwSize.X * (DWORD)csbi.dwSize.Y, written;
    COORD home; home.X = 0; home.Y = 0;
    FillConsoleOutputCharacterA(hOut, ' ', cells, home, &written);
    FillConsoleOutputAttribute(hOut, 7, cells, home, &written);
    SetConsoleCursorPosition(hOut, home);
}

// true neu kich thuoc/vi tri cua so console khac lan goi truoc (lan dau chi ghi nho, tra ve false)
bool consoleChanged(){
    static SHORT last[6];
    static bool have = false;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (!GetConsoleScreenBufferInfo(hOut, &csbi)) return false;
    SHORT cur[6] = { csbi.dwSize.X, csbi.dwSize.Y,
                     csbi.srWindow.Left, csbi.srWindow.Top,
                     csbi.srWindow.Right, csbi.srWindow.Bottom };
    bool changed = have && memcmp(last, cur, sizeof(cur)) != 0;
    memcpy(last, cur, sizeof(cur));
    have = true;
    return changed;
}

// ===================== MAU SAC VA VE MAN HINH =====================
// Ma mau console: 9 xanh duong, 10 xanh la, 11 xanh lo, 12 do, 13 tim, 14 vang, 6 vang sam (gan cam)
WORD colorOf(char c){
    switch (c) {
        case 'I': return 11;   // xanh lo
        case 'O': return 14;   // vang
        case 'T': return 13;   // tim
        case 'S': return 10;   // xanh la
        case 'Z': return 12;   // do
        case 'J': return 9;    // xanh duong
        case 'L': return 6;    // cam (gan dung)
        case '#': return 7;    // tuong xam sang
    }
    return 0;
}

void put(int r, int c, const string& s, WORD a){
    if (r < 0 || r >= SCR_H) return;
    for (size_t i = 0; i < s.size() && c + (int)i < SCR_W; i++){
        buf[r*SCR_W + c + i].Char.AsciiChar = s[i];
        buf[r*SCR_W + c + i].Attributes = a;
    }
}

string two(int v){ return string(v < 10 ? "0" : "") + to_string(v); }

// ve ban co cua mot nguoi tai cot ox (moi o 2 ky tu, "[ ]" chu den tren nen mau)
void drawBoard(Player& p, int ox){
    char t[H][W];
    memcpy(t, p.board, sizeof(t));
    if (p.alive && p.cur){
        int gy = p.ghostY();
            if (cfg.ghost && gy != p.y)                      // bong mo
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++)
                    if (p.cur->at(i, j) != ' ')
                        t[gy + i][p.x + j] = (char)(p.cur->at(i, j) + 32);
        for (int i = 0; i < 4; i++)                      // khoi that ve de len bong
            for (int j = 0; j < 4; j++)
                if (p.cur->at(i, j) != ' ')
                    t[p.y + i][p.x + j] = p.cur->at(i, j);
    }
    char cl, cr; cellChars(cl, cr);
    for (int i = 0; i < H; i++)
        for (int j = 0; j < W; j++){
            char ch = t[i][j];
            if (ch == ' ') continue;
            bool ghost = (ch >= 'a' && ch <= 'z');
            // bong mo: chi ve vien mau tren nen den; khoi that: nen mau, chu den
            WORD attr = ghost ? colorOf((char)(ch - 32)) : (WORD)(colorOf(ch) << 4);
            int idx = i*SCR_W + ox + j*2;
            buf[idx].Char.AsciiChar     = ghost ? '[' : cl;
            buf[idx].Attributes         = attr;
            buf[idx + 1].Char.AsciiChar = ghost ? ']' : cr;
            buf[idx + 1].Attributes     = attr;
        }
}
// Chi ghi hop bao nho nhat chua cac o thay doi trong cot [c0, c1), tu dong 0 den rows-1
void flushRegion(int c0, int c1, int rows){
    int minR = rows, maxR = -1, minC = c1, maxC = c0 - 1;
    for (int r = 0; r < rows; r++)
        for (int c = c0; c < c1; c++){
            const CHAR_INFO& a = buf[r*SCR_W + c];
            const CHAR_INFO& b = shown[r*SCR_W + c];
            if (!shownValid || a.Char.AsciiChar != b.Char.AsciiChar || a.Attributes != b.Attributes){
                if (r < minR) minR = r;
                if (r > maxR) maxR = r;
                if (c < minC) minC = c;
                if (c > maxC) maxC = c;
            }
        }
    if (maxR < 0) return;                        // khong co gi thay doi

    COORD size; size.X = SCR_W; size.Y = SCR_H;
    COORD from; from.X = (SHORT)minC; from.Y = (SHORT)minR;
    SMALL_RECT rc;
    rc.Left = (SHORT)minC; rc.Top = (SHORT)minR;
    rc.Right = (SHORT)maxC; rc.Bottom = (SHORT)maxR;
    WriteConsoleOutputA(hOut, buf, size, from, &rc);

    for (int r = minR; r <= maxR; r++)           // nho lai nhung o da ghi
        for (int c = minC; c <= maxC; c++)
            shown[r*SCR_W + c] = buf[r*SCR_W + c];
}

// ve mot o 2 ky tu "[ ]" tai dong r, cot c
void drawCell(int r, int c, char ch){
    if (r < 0 || r >= SCR_H || c < 0 || c + 1 >= SCR_W) return;
    WORD attr = colorOf(ch) << 4;
    char cl, cr; cellChars(cl, cr);
    int idx = r*SCR_W + c;
    buf[idx].Char.AsciiChar     = cl;
    buf[idx].Attributes         = attr;
    buf[idx + 1].Char.AsciiChar = cr;
    buf[idx + 1].Attributes     = attr;
}

// ve khoi ke tiep cua mot nguoi (ma tran 4x4) tai dong r0, cot c0
void drawNext(Player& p, int r0, int c0){
    Blocks* b = makeBlock(seq.at(p.seqIdx));     // phan tu tiep theo cua day = khoi se roi ke tiep
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (b->at(i, j) != ' ')
                drawCell(r0 + i, c0 + j*2, b->at(i, j));
    delete b;
}

void drawFrame(int mode, bool paused, int secLeft){
    for (int i = 0; i < SCR_H * SCR_W; i++){
        buf[i].Char.AsciiChar = ' ';
        buf[i].Attributes = 7;
    }
    drawBoard(pl[0], 0);

    int usedW, usedH;
    if (mode == 1){
        usedW = W*2 + 28;
        usedH = H;
        int c = W*2 + 2;
        Player& p = pl[0];
        put(1, c, "SCORE: " + to_string(p.score), 14);
        put(3, c, "LEVEL: " + to_string(p.level), 11);
        put(5, c, "LINES: " + to_string(p.lines), 10);
        put(7, c, "MODE : " + modeName, 13);
        put(9, c, "BEST : " + to_string(highScore), 12);
        put(11, c, keyName(keyMap[0][A_LEFT]) + "/" + keyName(keyMap[0][A_RIGHT]) + "  Di chuyen", 7);
        put(12, c, keyName(keyMap[0][A_ROTATE]) + "  Xoay", 7);
        put(13, c, keyName(keyMap[0][A_SOFT]) + "  Tha cham", 7);
        put(14, c, keyName(keyMap[0][A_HARD]) + "  Tha nhanh", 7);
        put(15, c, keyName(keyMap[0][A_PAUSE]) + "  Tam dung", 7);
        put(16, c, keyName(keyMap[0][A_QUIT]) + "  Ve menu", 7);
        put(1, c + 18, "NEXT", 15);
        drawNext(p, 2, c + 18);
        if (p.combo > 0) put(17, c, "COMBO x" + to_string(p.combo), 12);
        if (paused) put(18, c, "== TAM DUNG ==", 15);
    } else {
        usedW = 84;
        usedH = H + 3;
        drawBoard(pl[1], 54);
        int c = 31;
        put(1, c, "== 2 NGUOI CHOI ==", 15);
        put(3, c, "THOI GIAN: " + two(secLeft / 60) + ":" + two(secLeft % 60), 14);

        put(5, c, "<< NGUOI CHOI 1", 11);
        put(6, c, "DIEM : " + to_string(pl[0].score), 14);
        put(7, c, "LEVEL: " + to_string(pl[0].level), 11);
        put(8, c, "HANG : " + to_string(pl[0].lines), 10);
        if (pl[0].combo > 0) put(9, c, "COMBO x" + to_string(pl[0].combo), 12);
        put(10, c, "NGUOI CHOI 2 >>", 13);
        put(11, c, "DIEM : " + to_string(pl[1].score), 14);
        put(12, c, "LEVEL: " + to_string(pl[1].level), 11);
        put(13, c, "HANG : " + to_string(pl[1].lines), 10);
        if (pl[1].combo > 0) put(14, c, "COMBO x" + to_string(pl[1].combo), 12);
        put(15, c, "MODE : " + modeName, 13);

        put(5, c + 16, "NEXT", 15);
        drawNext(pl[0], 6, c + 13);
        put(10, c + 16, "NEXT", 15);
        drawNext(pl[1], 11, c + 13);
        put(H + 1, 0, "P1: " + keyHelp(0, false), 7);
        put(H + 2, 0, "P2: " + keyHelp(1, false), 7);
    }
    if (mode == 1){
        flushRegion(0, usedW, usedH);
    } else {                                     // 2 nguoi: ban 1 | giua | ban 2
        flushRegion(0, 30, usedH);
        flushRegion(30, 54, usedH);
        flushRegion(54, usedW, usedH);
    }
    shownValid = true;
}

// ===================== BANG XEP HANG =====================
const char* LB_FILE = "leaderboard.txt";
const int LB_MAX = 10;                       // so dong toi da cua bang xep hang
const double WEEK_SEC = 7.0 * 24 * 3600;     // lam moi sau 7 ngay

struct Entry { string name; int score; };
vector<Entry> weekly;                        // bang xep hang tuan (giam dan)
Entry allTime;                               // ky luc moi thoi dai (khong xoa khi sang tuan)
time_t weekStart = 0;                        // thoi diem bat dau tuan hien tai
string lastName = "";                        // ten nhap lan truoc

// File: dong 1 = weekStart, dong 2 = ky luc moi thoi dai, cac dong sau = bang tuan ("diem ten")
void saveLeaderboard(){
    ofstream f(LB_FILE);
    if (!f) return;
    f << (long long)weekStart << "\n";
    f << allTime.score << " " << (allTime.name.empty() ? "---" : allTime.name) << "\n";
    for (size_t i = 0; i < weekly.size(); i++)
        f << weekly[i].score << " " << weekly[i].name << "\n";
}

void loadLeaderboard(){
    weekly.clear();
    allTime.name = "---";
    allTime.score = 0;
    time_t now = time(0);
    weekStart = now;

    ifstream f(LB_FILE);
    long long ws;
    if (f && (f >> ws)){
        weekStart = (time_t)ws;
        f >> allTime.score >> allTime.name;
        Entry e;
        while (f >> e.score >> e.name) weekly.push_back(e);
    }

    // qua 7 ngay: xoa bang tuan, giu lai ky luc moi thoi dai
    if (difftime(now, weekStart) >= WEEK_SEC){
        weekly.clear();
        weekStart = now;
    }
    saveLeaderboard();
}

// Bo khoang trang, doi khoang trang giua thanh '_', chi giu ky tu in duoc, toi da 12 ky tu
string cleanName(const string& s){
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    string r;
    for (size_t i = a; i <= b && r.size() < 12; i++){
        unsigned char ch = (unsigned char)s[i];
        if (ch == ' ' || ch == '\t') r += '_';
        else if (ch >= 33 && ch < 127) r += (char)ch;
    }
    return r;
}

// Them diem vao bang tuan (moi nguoi chi giu diem cao nhat).
// Tra ve hang (1..LB_MAX) hoac 0 neu khong vao bang. newAll = true neu pha ky luc moi thoi dai.
int addToLeaderboard(const string& name, int sc, bool& newAll){
    newAll = false;
    if (sc > allTime.score){ allTime.score = sc; allTime.name = name; newAll = true; }

    bool found = false;
    for (size_t i = 0; i < weekly.size(); i++)
        if (weekly[i].name == name){
            found = true;
            if (sc > weekly[i].score) weekly[i].score = sc;
            break;
        }
    if (!found){
        Entry e; e.name = name; e.score = sc;
        weekly.push_back(e);
    }

    stable_sort(weekly.begin(), weekly.end(),
                [](const Entry& a, const Entry& b){ return a.score > b.score; });
    if ((int)weekly.size() > LB_MAX) weekly.resize(LB_MAX);
    saveLeaderboard();

    for (size_t i = 0; i < weekly.size(); i++)
        if (weekly[i].name == name) return (int)i + 1;
    return 0;
}

// ===================== MENU =====================
void setColor(WORD a){ SetConsoleTextAttribute(hOut, a); }
// 1 = Classic, 2 = 2 nguoi, 0 = thoat
int menuMode(){
    system("cls");
    setColor(14); cout << "========== TETRIS ==========\n\n";
    setColor(15); cout << "Chon che do:\n\n";
    setColor(10); cout << "  1. Classic       (1 nguoi, choi lay diem)\n";
    setColor(11); cout << "  2. 2 nguoi choi  (cung thu tu block, toi da 5 phut)\n";
    setColor(13); cout << "  3. Bang xep hang tuan\n";
    setColor(12); cout << "  4. Cai dat\n";
    setColor(7);  cout << "  Q. Thoat\n\n";
    cout << "Classic : " << keyHelp(0, true) << "\n";
    cout << "2 nguoi : P1 = " << keyHelp(0, false) << "\n";
    cout << "          P2 = " << keyHelp(1, false) << "\n";
    while (true){
        int c = getch();
        if (c == 0 || c == 224){ getch(); continue; }
        if (c == '1') return 1;
        if (c == '2') return 2;
        if (c == '3') return 3;
        if (c == '4') return 4;
        if (c == 'q' || c == 'Q') return 0;
    }
}

// tra ve toc do goc (ms), 0 = quay lai
int menuDifficulty(){
    system("cls");
    setColor(14); cout << "========== DO KHO ==========\n\n";
    setColor(10); cout << "  1. De      (khoi roi cham)\n";
    setColor(14); cout << "  2. Thuong  (toc do vua)\n";
    setColor(12); cout << "  3. Kho     (khoi roi nhanh)\n";
    setColor(7);  cout << "  Q. Quay lai\n";
    while (true){
        int c = getch();
        if (c == 0 || c == 224){ getch(); continue; }
        if (c == '1'){ modeName = "De";     return 700; }
        if (c == '2'){ modeName = "Thuong"; return 500; }
        if (c == '3'){ modeName = "Kho";    return 300; }
        if (c == 'q' || c == 'Q') return 0;
    }
}

void showLeaderboard(){
    system("cls");
    setColor(14); cout << "======== BANG XEP HANG TUAN (Classic) ========\n\n";
    if (weekly.empty()){
        setColor(7); cout << "  Chua co ai ghi diem trong tuan nay.\n";
    }
    for (size_t i = 0; i < weekly.size(); i++){
        setColor(i == 0 ? 14 : (i == 1 ? 15 : (i == 2 ? 11 : 7)));
        cout << "  " << setw(2) << (i + 1) << ". " << left << setw(14) << weekly[i].name
             << right << setw(8) << weekly[i].score << "\n";
    }
    setColor(12);
    cout << "\n  KY LUC MOI THOI DAI: ";
    if (allTime.score > 0) cout << allTime.score << " (" << allTime.name << ")\n";
    else cout << "chua co\n";

    double remain = WEEK_SEC - difftime(time(0), weekStart);
    if (remain < 0) remain = 0;
    int hrs = (int)(remain / 3600);
    setColor(7);
    cout << "\n  Bang tuan lam moi sau: " << hrs / 24 << " ngay " << hrs % 24 << " gio\n";
    cout << "  (ky luc moi thoi dai duoc giu lai)\n";
    cout << "\n  Bam phim bat ky de quay lai...";
    int c = getch();
    if (c == 0 || c == 224) getch();
}

int clampInt(int v, int lo, int hi){ return v < lo ? lo : (v > hi ? hi : v); }

// ap am luong da luu vao SoundManager (thang 0..10 -> 0..1000)
void applyAudioSettings(){
    sound.setSfxVolume(cfg.sfxVol * 100);
    sound.setBGMVolume(cfg.musicVol * 100);
}

// thanh hien thi muc 0..10, vi du [#####-----] 5
string bar(int v){ return "[" + string(v, '#') + string(10 - v, '-') + "] " + to_string(v); }

// doc 1 phim cho menu: mui ten doi thanh w/a/s/d, chu hoa doi thanh chu thuong
int readMenuKey(){
    int c = getch();
    if (c == 0 || c == 224){
        int c2 = getch();
        if (c2 == 72) return 'w';
        if (c2 == 80) return 's';
        if (c2 == 75) return 'a';
        if (c2 == 77) return 'd';
        return 0;
    }
    if (c >= 'A' && c <= 'Z') c += 32;
    return c;
}

const char* actionName[A_COUNT] = { "Sang trai", "Sang phai", "Xoay", "Tha cham",
                                    "Tha nhanh", "Thoat / Dau hang", "Tam dung" };

// Nguoi 1 / Classic doc phim bang getch nen chi nhan chu cai, so, Space, Enter
bool okForClassic(int vk){
    return (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || vk == VK_SPACE || vk == VK_RETURN;
}

// doc 1 phim, doi ra ma VK. Tra ve -1 = huy (Esc), 0 = khong nhan ra
int readVk(){
    int c = getch();
    if (c == 0 || c == 224){
        int c2 = getch();
        if (c2 == 72) return VK_UP;
        if (c2 == 80) return VK_DOWN;
        if (c2 == 75) return VK_LEFT;
        if (c2 == 77) return VK_RIGHT;
        return 0;
    }
    if (c == 27) return -1;
    if (c == 13) return VK_RETURN;
    if (c == ' ') return VK_SPACE;
    SHORT r = VkKeyScanA((char)c);
    if (r == -1) return 0;
    return r & 0xFF;
}

void keyConfigMenu(){
    const int TOTAL = A_COUNT + (A_COUNT - 1);   // 7 hanh dong nguoi 1 + 6 hanh dong nguoi 2 (khong co tam dung)
    int sel = 0;
    string msg = "";
    while (true){
        system("cls");
        setColor(14); cout << "======== DOI PHIM DIEU KHIEN ========\n\n";
        for (int idx = 0; idx < TOTAL; idx++){
            int pi = (idx < A_COUNT) ? 0 : 1;
            int a  = (idx < A_COUNT) ? idx : idx - A_COUNT;
            if (idx == 0){ setColor(11); cout << "  NGUOI 1 / CLASSIC\n"; }
            if (idx == A_COUNT){ setColor(13); cout << "\n  NGUOI 2 (chi che do 2 nguoi)\n"; }
            setColor(idx == sel ? 15 : 7);
            cout << (idx == sel ? "    > " : "      ") << left << setw(20) << actionName[a]
                 << right << keyName(keyMap[pi][a]) << "\n";
        }
        setColor(7);
        cout << "\n  W/S: chon     Enter: doi phim     Q: quay lai\n";
        if (!msg.empty()){ setColor(12); cout << "  " << msg << "\n"; setColor(7); msg = ""; }

        int c = readMenuKey();
        if (c == 'q' || c == 27) break;
        if (c == 'w') sel = (sel + TOTAL - 1) % TOTAL;
        else if (c == 's') sel = (sel + 1) % TOTAL;
        else if (c == 13 || c == ' '){
            int pi = (sel < A_COUNT) ? 0 : 1;
            int a  = (sel < A_COUNT) ? sel : sel - A_COUNT;
            cout << "\n  Bam phim moi cho '" << actionName[a] << "' (Esc = huy): ";
            int vk = readVk();
            if (vk == -1) continue;
            if (vk == 0){ msg = "Khong nhan ra phim nay."; continue; }
            if (pi == 0 && !okForClassic(vk)){ msg = "Nguoi 1 / Classic chi dung chu cai, so, Space hoac Enter."; continue; }

            bool dup = false;                    // khong cho trung voi hanh dong khac
            for (int i = 0; i < 2; i++)
                for (int b = 0; b < A_COUNT; b++){
                    if (i == 1 && b == A_PAUSE) continue;
                    if (i == pi && b == a) continue;
                    if (keyMap[i][b] == vk) dup = true;
                }
            if (dup){ msg = "Phim nay dang dung cho hanh dong khac."; continue; }
            keyMap[pi][a] = vk;
        }
    }
}

void settingsMenu(){
    const int N = 6;
    int sel = 0;
    while (true){
        system("cls");
        setColor(14); cout << "============ CAI DAT ============\n\n";
        for (int i = 0; i < N; i++){
            setColor(i == sel ? 15 : 7);
            cout << (i == sel ? "  > " : "    ");
            switch (i){
                case 0: cout << "Am luong hieu ung  : " << bar(cfg.sfxVol); break;
                case 1: cout << "Am luong nhac nen  : " << bar(cfg.musicVol); break;
                case 2: cout << "Kieu o (giao dien) : " << themeName(cfg.theme); break;
                case 3: cout << "Bong mo vi tri dat : " << (cfg.ghost ? "Bat" : "Tat"); break;
                case 4: cout << "Doi phim dieu khien"; break;
                default: cout << "Khoi phuc mac dinh"; break;
            }
            cout << "\n";
        }
        setColor(7);
        cout << "\n  W/S hoac Len/Xuong: chon     A/D hoac Trai/Phai: doi gia tri\n";
        cout << "  Enter: vao muc               Q: quay lai (tu dong luu)\n";

        int c = readMenuKey();
        if (c == 'q' || c == 27) break;
        if (c == 'w') sel = (sel + N - 1) % N;
        else if (c == 's') sel = (sel + 1) % N;
        else if (c == 'a' || c == 'd'){
            int d = (c == 'd') ? 1 : -1;
            if (sel == 0){
                cfg.sfxVol = clampInt(cfg.sfxVol + d, 0, 10);
                sound.setSfxVolume(cfg.sfxVol * 100);
                sound.playSFX(SoundEffect::LineClear);          // nghe thu
            }
            else if (sel == 1){
                cfg.musicVol = clampInt(cfg.musicVol + d, 0, 10);
                sound.setBGMVolume(cfg.musicVol * 100);
                sound.previewBGM();                             // nghe thu
            }
            else if (sel == 2) cfg.theme    = (cfg.theme + 3 + d) % 3;
            else if (sel == 3) cfg.ghost    = !cfg.ghost;
        } else if (c == 13 || c == ' '){
            if (sel == 3) cfg.ghost = !cfg.ghost;
            else if (sel == 4) keyConfigMenu();
            else if (sel == 5){ resetSettings(); applyAudioSettings(); }
        }
    }
    saveSettings();
}

int gWinner = -1;         // -1 hoa, 0 = nguoi 1 thang, 1 = nguoi 2 thang
string gReason;

int cmpScore(){
    if (pl[0].score > pl[1].score) return 0;
    if (pl[1].score > pl[0].score) return 1;
    return -1;
}

// tra ve false neu ve menu ngay (Classic bam Q), true neu van ket thuc (hien ket qua)
bool runGame(int mode, int base){
    int n = (mode == 1) ? 1 : 2;
    seq.v.clear();
    for (int i = 0; i < n; i++) pl[i].reset(base, seq);
    resetKeys();
    gWinner = -1;
    gReason = "";
    system("cls");
    shownValid = false;                          // man hinh vua bi xoa: ve lai toan bo o khung dau
    consoleChanged();                            // [RESIZE] ghi nho kich thuoc cua so luc bat dau
    while (kbhit()) getch();                     // xoa phim con sot truoc khi vao game

    sound.playBGM("assets/audio/bgm.wav", true);

    DWORD start = GetTickCount();
    DWORD lastSizeCheck = start;                 // [RESIZE]
    bool paused = false, ended = false, toMenu = false, dirty = true;
    int shownSec = -1, secLeft = 0;

    while (!ended){
        DWORD now = GetTickCount();

        // [RESIZE] moi 0,1 giay kiem tra cua so; doi kich thuoc thi xoa sach va ve lai toan bo
        if ((int)(now - lastSizeCheck) >= 100){
            lastSizeCheck = now;
            if (consoleChanged()){
                clearScreen();
                shownValid = false;
                dirty = true;
            }
        }

        if (mode == 1){
            // Classic: doc phim tu hang doi console (muot, khong sot phim)
            Player& p = pl[0];
            while (kbhit() && !ended){
                int c = getch();
                if (c == 0 || c == 224){ getch(); continue; }   // mui ten: bo qua
                int k = (c >= 'a' && c <= 'z') ? c - 32 : c;    // doi sang chu hoa de so voi keyMap
                dirty = true;

                if (k == keyMap[0][A_QUIT]){ toMenu = true; ended = true; break; }
                if (k == keyMap[0][A_PAUSE]){
                    paused = !paused;
                    if (paused) sound.pauseBGM();
                    else { sound.resumeBGM(); p.lastDrop = now; }
                    continue;
                }
                if (paused) continue;

                if (k == keyMap[0][A_LEFT])   { p.left(); sound.playSFX(SoundEffect::Move); }
                if (k == keyMap[0][A_RIGHT])  { p.right(); sound.playSFX(SoundEffect::Move); }
                if (k == keyMap[0][A_SOFT])   { p.soft(); sound.playSFX(SoundEffect::SoftDrop); }
                if (k == keyMap[0][A_ROTATE]) { p.rot(); sound.playSFX(SoundEffect::Rotate); }
                if (k == keyMap[0][A_HARD])   { p.hard(seq); sound.playSFX(SoundEffect::HardDrop); }
            }
            if (ended) break;
        } else {
            // 2 nguoi: doc trang thai tung phim de hai nguoi bam cung luc
            for (int i = 0; i < 2; i++){
                Player& p = pl[i];
                bool kl = keyHit(i, A_LEFT,   true,  now);
                bool kr = keyHit(i, A_RIGHT,  true,  now);
                bool ks = keyHit(i, A_SOFT,   true,  now);
                bool kt = keyHit(i, A_ROTATE, false, now);
                bool kh = keyHit(i, A_HARD,   false, now);
                bool kq = keyHit(i, A_QUIT,   false, now);

                if (kq){                         // dau hang: nguoi bam thua
                    gWinner = 1 - i;
                    gReason = string("Nguoi choi ") + (i == 0 ? "1" : "2") + " dau hang";
                    ended = true;
                    break;
                }
                if (p.alive){
                    if (kl) { p.left(); sound.playSFX(SoundEffect::Move); }
                    if (kr) { p.right(); sound.playSFX(SoundEffect::Move); }
                    if (ks) { p.soft(); sound.playSFX(SoundEffect::SoftDrop); }
                    if (kt) { p.rot(); sound.playSFX(SoundEffect::Rotate); }
                    if (kh) { p.hard(seq); sound.playSFX(SoundEffect::HardDrop); }
                    if (kl || kr || ks || kt || kh) dirty = true;
                }
            }
            if (ended) break;
        }

        if (!paused){
            for (int i = 0; i < n; i++){
                DWORD prevDrop = pl[i].lastDrop;
                bool changed = pl[i].tick(now, seq);
                if (pl[i].alive && pl[i].lastDrop != prevDrop){
                    sound.playBGMTick();
                }
                if (changed) dirty = true;
            }
        }

        // kiem tra ket thuc
        if (mode == 1){
            if (pl[0].score > highScore) highScore = pl[0].score;
            if (!pl[0].alive){ ended = true; gReason = "GAME OVER"; }
        } else {
            bool d0 = !pl[0].alive, d1 = !pl[1].alive;
            if (d0 || d1){
                ended = true;
                if (d0 && d1){ gWinner = cmpScore(); gReason = "Ca hai day bang cung luc, so sanh diem"; }
                else if (d0){ gWinner = 1; gReason = "Nguoi choi 1 day bang"; }
                else        { gWinner = 0; gReason = "Nguoi choi 2 day bang"; }
            } else if (now - start >= MATCH_MS){
                ended = true;
                gWinner = cmpScore();
                gReason = "Het 5 phut, so sanh diem";
            }
            secLeft = (now - start >= MATCH_MS) ? 0 : (int)((MATCH_MS - (now - start) + 999) / 1000);
            if (secLeft != shownSec){ shownSec = secLeft; dirty = true; }
        }

        if (dirty){ drawFrame(mode, paused, secLeft); dirty = false; }
        Sleep(2);
    }

    if (!toMenu) sound.playSFX(SoundEffect::GameOver);
    sound.stopBGM();

    if (toMenu) return false;
    drawFrame(mode, false, secLeft);             // khung hinh cuoi
    Sleep(1500);
    while (kbhit()) getch();
    return true;
}
// Hoi ten va ghi diem vao bang xep hang (chi Classic)
void recordScore(int sc){
    if (sc <= 0) return;
    setColor(15);
    cout << "\n  Nhap ten de luu vao bang xep hang";
    if (!lastName.empty()) cout << " (Enter = " << lastName << ", '-' = bo qua)";
    else cout << " (Enter = bo qua)";
    cout << ": ";
    setColor(7);

    CONSOLE_CURSOR_INFO ci;
    ci.dwSize = 10; ci.bVisible = TRUE;
    SetConsoleCursorInfo(hOut, &ci);             // hien con tro de nhap
    while (kbhit()) getch();
    string line;
    getline(cin, line);
    ci.dwSize = 1; ci.bVisible = FALSE;
    SetConsoleCursorInfo(hOut, &ci);

    if (line == "-") return;
    string name = cleanName(line);
    if (name.empty()) name = lastName;
    if (name.empty()){ cout << "\n  (Khong luu diem)\n"; return; }
    lastName = name;

    bool newAll;
    int rank = addToLeaderboard(name, sc, newAll);
    setColor(10);
    if (rank > 0) cout << "\n  Da luu! Xep hang tuan cua " << name << ": #" << rank << "\n";
    else cout << "\n  Chua vao top " << LB_MAX << " cua tuan nay.\n";
    if (newAll){ setColor(12); cout << "  KY LUC MOI THOI DAI!\n"; }
    setColor(7);
}

// true = choi lai, false = ve menu
bool resultScreen(int mode){
    system("cls");
    setColor(14); cout << "============== TONG KET ==============\n\n";
    if (mode == 1){
        setColor(12); cout << "  GAME OVER\n\n";
        setColor(7);
        cout << "  Che do  : Classic (" << modeName << ")\n";
        cout << "  Diem    : " << pl[0].score << "\n";
        cout << "  So hang : " << pl[0].lines << "\n";
        cout << "  Cap do  : " << pl[0].level << "\n";
        recordScore(pl[0].score);
    } else {
        setColor(10);
        if (gWinner == 0)      cout << "  NGUOI CHOI 1 THANG!\n\n";
        else if (gWinner == 1) cout << "  NGUOI CHOI 2 THANG!\n\n";
        else                   cout << "  HOA!\n\n";
        setColor(7);
        cout << "  Ly do   : " << gReason << "\n\n";

        const char* r0 = (gWinner == 0) ? "THANG" : (gWinner == 1 ? "THUA" : "HOA");
        const char* r1 = (gWinner == 1) ? "THANG" : (gWinner == 0 ? "THUA" : "HOA");
        cout << "  Nguoi 1 : " << r0 << " | Diem " << pl[0].score
             << " | Hang " << pl[0].lines << " | Cap " << pl[0].level << "\n";
        cout << "  Nguoi 2 : " << r1 << " | Diem " << pl[1].score
             << " | Hang " << pl[1].lines << " | Cap " << pl[1].level << "\n";
    }
    setColor(15);
    cout << "\n  R. Choi lai      M. Ve menu\n";
    setColor(7);
    while (true){
        int c = getch();
        if (c == 0 || c == 224){ getch(); continue; }
        if (c == 'r' || c == 'R') return true;
        if (c == 'm' || c == 'M') return false;
    }
}

int main(){
    srand(time(0));
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    loadSettings();
    loadLeaderboard();
    
    sound.init("assets/audio");
    applyAudioSettings();
    
    highScore = weekly.empty() ? 0 : weekly[0].score;   // BEST = diem cao nhat tuan
    setTimerResolution(true);
    CONSOLE_CURSOR_INFO ci;
    ci.dwSize = 1;
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hOut, &ci);

    while (true){
        int mode = menuMode();
        if (mode == 0) break;
        if (mode == 3){ showLeaderboard(); continue; }
        if (mode == 4){ settingsMenu(); continue; }
        int base = menuDifficulty();
        if (base == 0) continue;                 // quay lai chon che do

        while (true){
            if (!sound.playBGM("assets/audio/bgm.wav", true)){
                cerr << "[Audio] Khong mo duoc bgm.wav\n";
            }
            if (!runGame(mode, base)) break;     // Q: ve menu
            if (!resultScreen(mode)) break;      // M: ve menu, R: choi lai
        }
    }
    
    sound.stopBGM();
    ci.bVisible = TRUE;
    SetConsoleCursorInfo(hOut, &ci);
    setColor(7);
    setTimerResolution(false);
    return 0;
}
