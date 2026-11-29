#include <iostream>
#include <conio.h>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include <string>
#include <vector>
using namespace std;
#define H 20
#define W 15
#define SCR_W (W*2 + 22)

char board[H][W];
int x, y;

// ---- trang thai game ----
int score = 0, level = 1, totalLines = 0;
int baseSpeed = 500;         // toc do goc theo do kho (ms)
int speed = 500;             // toc do hien tai (ms)
const int SPEED_STEP = 40;   // moi level giam bay nhieu ms
const int SPEED_MIN  = 80;   // toc do nhanh nhat
int highScore = 0;
string modeName = "Thuong";

HANDLE hOut;
CHAR_INFO buf[H * SCR_W];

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
int seqIdx = 0;

Blocks* cur = NULL;

// ===================== LOGIC GAME =====================
bool fits(const Blocks& blk, int nx, int ny){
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

bool canMove(int dx, int dy){
    return fits(*cur, x + dx, y + dy);
}

// thu xoay tren ban sao, co wall-kick; xoay duoc thi thay khoi hien tai
void tryRotate(){
    int kicks[5] = {0, 1, -1, 2, -2};
    for (int k = 0; k < 5; k++){
        Blocks* t = cur->clone();
        t->rotate();                         // da hinh: xoay theo loai khoi
        if (fits(*t, x + kicks[k], y)){
            delete cur;
            cur = t;
            x += kicks[k];
            return;
        }
        delete t;
    }
}

void block2Board(){
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (cur->at(i, j) != ' ')
                board[y+i][x+j] = cur->at(i, j);
}

void boardDelBlock(){
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (cur->at(i, j) != ' ')
                board[y+i][x+j] = ' ';
}

void initBoard(){
    for (int i = 0; i < H; i++)
        for (int j = 0; j < W; j++)
            if (i == 0 || i == H-1 || j == 0 || j == W-1) board[i][j] = '#';
            else board[i][j] = ' ';
}

void spawnBlock() {
    delete cur;
    x = 5; y = 1;
    int code = seq.at(seqIdx++);
    int t = code / 2;
    switch (t) {
        case 0: cur = new IBlock(); break;
        case 1: cur = new OBlock(); break;
        case 2: cur = new TBlock(); break;
        case 3: cur = new SBlock(); break;
        case 4: cur = new ZBlock(); break;
        case 5: cur = new JBlock(); break;
        default: cur = new LBlock(); break;
    }
    if (t == 0 && (code % 2)) cur->rotate();   // khoi I: dung hoac ngang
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

void updateSpeed(){
    speed = baseSpeed - (level - 1) * SPEED_STEP;
    if (speed < SPEED_MIN) speed = SPEED_MIN;
}

// 1/2/3/4 hang = 100/300/500/800 diem, nhan voi level
void addScore(int cleared){
    static const int pts[5] = {0, 100, 300, 500, 800};
    if (cleared < 1 || cleared > 4) return;
    score += pts[cleared] * level;
    totalLines += cleared;
    level = totalLines / 10 + 1;             // moi 10 hang len 1 cap
    updateSpeed();
}

// dat khoi len ban, an diem, sinh khoi moi. Tra ve false neu thua
bool lockPiece(){
    block2Board();
    addScore(removeLine());
    spawnBlock();
    return canMove(0, 0);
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
    for (size_t i = 0; i < s.size() && c + (int)i < SCR_W; i++){
        buf[r*SCR_W + c + i].Char.AsciiChar = s[i];
        buf[r*SCR_W + c + i].Attributes = a;
    }
}

void draw(bool paused){
    for (int i = 0; i < H * SCR_W; i++){
        buf[i].Char.AsciiChar = ' ';
        buf[i].Attributes = 7;
    }
    // ban co: moi o rong 2 ky tu, nen mau + chu den "[ ]" tao vien den
    for (int i = 0; i < H; i++)
        for (int j = 0; j < W; j++){
            char ch = board[i][j];
            if (ch == ' ') continue;
            WORD col = colorOf(ch);
            WORD attr = col << 4;                       // nen mau, chu den
            buf[i*SCR_W + j*2].Char.AsciiChar     = '[';
            buf[i*SCR_W + j*2].Attributes         = attr;
            buf[i*SCR_W + j*2 + 1].Char.AsciiChar = ']';
            buf[i*SCR_W + j*2 + 1].Attributes     = attr;
        }
    // bang thong tin ben phai
    int c = W*2 + 2;
    put(1, c, "SCORE: " + to_string(score), 14);
    put(3, c, "LEVEL: " + to_string(level), 11);
    put(5, c, "LINES: " + to_string(totalLines), 10);
    put(7, c, "MODE : " + modeName, 13);
    put(9, c, "BEST : " + to_string(highScore), 12);
    put(11, c, "A / D   Di chuyen", 7);
    put(12, c, "W       Xoay", 7);
    put(13, c, "X       Tha cham", 7);
    put(14, c, "Space   Tha nhanh", 7);
    put(15, c, "P       Tam dung", 7);
    put(16, c, "Q       Ve menu", 7);
    if (paused) put(18, c, "== TAM DUNG ==", 15);

    COORD size = {SCR_W, H};
    COORD zero = {0, 0};
    SMALL_RECT region = {0, 0, SCR_W - 1, H - 1};
    WriteConsoleOutputA(hOut, buf, size, zero, &region);
}

// ===================== MENU =====================
void setColor(WORD a){ SetConsoleTextAttribute(hOut, a); }

// tra ve false neu chon thoat
bool menu(){
    system("cls");
    setColor(14); cout << "========== TETRIS ==========\n\n";
    setColor(15); cout << "Che do thuong (Classic) - chon do kho:\n\n";
    setColor(10); cout << "  1. De      (khoi roi cham)\n";
    setColor(14); cout << "  2. Thuong  (toc do vua)\n";
    setColor(12); cout << "  3. Kho     (khoi roi nhanh)\n";
    setColor(7);  cout << "  Q. Thoat\n\n";
    cout << "Phim: A/D di chuyen | W xoay | X tha cham\n";
    cout << "      Space tha nhanh | P tam dung | Q ve menu\n";
    while (true){
        int c = getch();
        if (c == 0 || c == 224){             // bo qua phim mui ten
            getch();
            continue;
        }
        if (c == '1'){ baseSpeed = 700; modeName = "De";     return true; }
        if (c == '2'){ baseSpeed = 500; modeName = "Thuong"; return true; }
        if (c == '3'){ baseSpeed = 300; modeName = "Kho";    return true; }
        if (c == 'q' || c == 'Q') return false;
    }
}

// ===================== VONG CHOI =====================
void playGame(){
    initBoard();
    score = 0; level = 1; totalLines = 0;
    updateSpeed();
    seq.v.clear();
    seqIdx = 0;
    spawnBlock();
    system("cls");

    DWORD lastDrop = GetTickCount();
    bool quit = false, over = false, paused = false;

    while (!quit && !over){
        boardDelBlock();
        bool dirty = false;

        // doc het tat ca phim dang cho
        while (kbhit() && !over){
            int c = getch();
            if (c == 0 || c == 224){             // phim mui ten: doc va bo ca 2 ma
                getch();
                continue;
            }
            if (c >= 'A' && c <= 'Z') c += 32;   // doi sang chu thuong
            dirty = true;

            if (c == 'q'){ quit = true; break; }
            if (c == 'p'){
                paused = !paused;
                if (!paused) lastDrop = GetTickCount();
                continue;
            }
            if (paused) continue;

            if (c == 'a' && canMove(-1, 0)) x--;
            if (c == 'd' && canMove( 1, 0)) x++;
            if (c == 'x' && canMove( 0, 1)) y++;
            if (c == 'w') tryRotate();
            if (c == ' '){                       // tha nhanh
                while (canMove(0, 1)) y++;
                if (!lockPiece()) over = true;
                lastDrop = GetTickCount();
            }
        }

        // trong luc theo thoi gian, toc do lay tu speed
        DWORD now = GetTickCount();
        if (!paused && !over && now - lastDrop >= (DWORD)speed){
            lastDrop = now;
            if (canMove(0, 1)) y++;
            else if (!lockPiece()) over = true;   // khoi moi khong con cho -> thua
            dirty = true;
        }

        block2Board();
        if (score > highScore) highScore = score;
        if (dirty) draw(paused);
        Sleep(10);
    }

    if (over){
        draw(false);
        COORD p = {0, H + 1};
        SetConsoleCursorPosition(hOut, p);
        setColor(12); cout << "GAME OVER";
        setColor(7);  cout << "  -  Diem: " << score << "  Level: " << level << "\n";
        cout << "Nhan phim bat ky de ve menu...";
        while (kbhit()) getch();                 // xoa phim con sot
        getch();
    }
}

int main()
{
    srand(time(0));
    hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci = {1, FALSE};         // an con tro
    SetConsoleCursorInfo(hOut, &ci);

    while (menu())
        playGame();

    ci.bVisible = TRUE;
    SetConsoleCursorInfo(hOut, &ci);
    setColor(7);
    delete cur;
    return 0;
}
