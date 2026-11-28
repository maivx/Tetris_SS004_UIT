#include <iostream>
#include <conio.h>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include <string>
using namespace std;
#define H 20
#define W 15
char board[H][W] = {};

int x, y;

int speed = 500;             // thoi gian cho giua 2 lan roi (ms)
const int SPEED_STEP = 40;   // moi hang xoa duoc thi giam bay nhieu ms
const int SPEED_MIN  = 80;   // toc do nhanh nhat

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

// ===================== KHOI 2 TRANG THAI =====================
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

// ===================== KHOI XOAY 4 HUONG (dung rotate mac dinh) =====================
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

// ===================== GAME =====================
Blocks* cur = NULL;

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
        t->rotate();                         // goi dung ham xoay theo loai khoi (da hinh)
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
    for (int i = 0 ; i < H ; i++)
        for (int j = 0 ; j < W ; j++)
            if (i == 0 || i == H-1 || j == 0 || j == W-1) board[i][j] = '#';
            else board[i][j] = ' ';
}

void draw(){
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), {0, 0});

    string s;
    for (int i = 0; i < H; i++) {
        for (int j = 0; j < W; j++) s += board[i][j];
        s += '\n';
    }
    s += "Speed: " + to_string(speed) + " ms   \n";
    cout << s;
}

void spawnBlock() {
    delete cur;
    x = 5; y = 1;
    int b = rand() % 7;
    switch (b) {
        case 0: cur = new IBlock(); break;
        case 1: cur = new OBlock(); break;
        case 2: cur = new TBlock(); break;
        case 3: cur = new SBlock(); break;
        case 4: cur = new ZBlock(); break;
        case 5: cur = new JBlock(); break;
        default: cur = new LBlock(); break;
    }
    if (b == 0 && rand() % 2) cur->rotate();   // khoi I: 50% doc, 50% ngang
}

void removeLine(){
    int i = H - 2;
    while (i >= 1){
        bool full = true;
        for (int j = 1; j < W - 1; j++)
            if (board[i][j] == ' '){
                full = false;
                break;
            }

        if (full){
            for (int k = i; k > 1; k--)
                for (int j = 1; j < W - 1; j++)
                    board[k][j] = board[k-1][j];

            for (int j = 1; j < W - 1; j++)
                board[1][j] = ' ';
        }
        else i--;
    }
}

int countFullLines(){
    int cnt = 0;
    for (int i = 1; i < H-1; i++){
        bool full = true;
        for (int j = 1; j < W-1; j++)
            if (board[i][j] == ' ') { full = false; break; }
        if (full) cnt++;
    }
    return cnt;
}

void increaseSpeed(){
    speed -= SPEED_STEP;
    if (speed < SPEED_MIN) speed = SPEED_MIN;
}

int main()
{
    srand(time(0));
    initBoard();
    spawnBlock();
    system("cls");

    DWORD lastDrop = GetTickCount();
    bool quit = false;

    while (!quit){
        boardDelBlock();
        bool dirty = false;

        while (kbhit()){
            char c = getch();
            if (c == 'a' && canMove(-1,0)) x--;
            if (c == 'd' && canMove( 1,0)) x++;
            if (c == 'x' && canMove( 0,1)) y++;
            if (c == 'w') tryRotate();
            if (c == 'q') quit = true;
            dirty = true;
        }

        DWORD now = GetTickCount();
        if (now - lastDrop >= (DWORD)speed){
            lastDrop = now;
            if (canMove(0,1)) y++;
            else{
                block2Board();
                int cleared = countFullLines();
                removeLine();
                for (int i = 0; i < cleared; i++) increaseSpeed();
                spawnBlock();

                if (!canMove(0,0)){          // khoi moi khong con cho -> thua
                    block2Board();
                    draw();
                    cout << "GAME OVER\n";
                    break;
                }
            }
            dirty = true;
        }

        block2Board();
        if (dirty) draw();
        Sleep(10);
    }

    delete cur;
    return 0;
}
