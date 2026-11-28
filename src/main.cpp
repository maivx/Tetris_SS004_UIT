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

int x, y, b;

int speed = 500;             // thoi gian cho giua 2 lan roi (ms)
const int SPEED_STEP = 40;   // moi hang xoa duoc thi giam bay nhieu ms
const int SPEED_MIN  = 80;   // toc do nhanh nhat

char blocks[][4][4] = {
    {{' ', 'I', ' ', ' '},
     {' ', 'I', ' ', ' '},
     {' ', 'I', ' ', ' '},
     {' ', 'I', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {' ', 'O', 'O', ' '},
     {' ', 'O', 'O', ' '},
     {' ', ' ', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {' ', 'T', ' ', ' '},
     {'T', 'T', 'T', ' '},
     {' ', ' ', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {' ', 'S', 'S', ' '},
     {'S', 'S', ' ', ' '},
     {' ', ' ', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {'Z', 'Z', ' ', ' '},
     {' ', 'Z', 'Z', ' '},
     {' ', ' ', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {'J', ' ', ' ', ' '},
     {'J', 'J', 'J', ' '},
     {' ', ' ', ' ', ' '}},

    {{' ', ' ', ' ', ' '},
     {' ', ' ', 'L', ' '},
     {'L', 'L', 'L', ' '},
     {' ', ' ', ' ', ' '}}
};

char curblocks[4][4];

void rotateBlock() {
    char tmp[4][4];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            tmp[j][3-i] = curblocks[i][j];

    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            curblocks[i][j] = tmp[i][j];
}

bool canMove(int dx, int dy, bool Rotated = false){
    for (int i = 0; i < 4; i++ )
        for (int j = 0; j < 4; j++ ) {
            int ni = Rotated ? j : i;
            int nj = Rotated ? 3-i : j;
            if (curblocks[i][j] != ' ') {
                int xt = x + nj + dx;
                int yt = y + ni + dy;
                if (xt < 1 || xt >= W-1 || yt >= H-1 ) return false;
                if (board[yt][xt] != ' ') return false;
            }
        }
    return true;
}

void block2Board(){
    for (int i = 0; i < 4; i++ )
        for (int j = 0; j < 4; j++ )
            if (curblocks[i][j] != ' ')
                board[y+i][x+j] = curblocks[i][j];
}

void boardDelBlock(){
    for (int i = 0; i < 4; i++ )
        for (int j = 0; j < 4; j++ )
            if (curblocks[i][j] != ' ')
                board[y+i][x+j] = ' ';
}

void initBoard(){
    for (int i = 0 ; i < H ; i++)
        for (int j = 0 ; j < W ; j++)
            if (i == 0 || i == H-1 || j == 0 || j == W-1) board[i][j] = '#';
            else board[i][j] = ' ';
}

void draw(){
    // dua con tro ve goc tren trai thay vi xoa man hinh de khong bi nhay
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
    x = 5; y = 1; b = rand()%7;          // 7 loai khoi, I chi con 1 khoi trong mang
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            curblocks[i][j] = blocks[b][i][j];

    if (b == 0 && rand()%2) rotateBlock();   // khoi I: 50% doc, 50% ngang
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
    system("cls");                      // chi xoa man hinh 1 lan luc dau

    DWORD lastDrop = GetTickCount();
    bool quit = false;

    while (!quit){
        boardDelBlock();
        bool dirty = false;

        // doc het tat ca phim dang cho
        while (kbhit()){
            char c = getch();
            if (c == 'a' && canMove(-1,0)) x--;
            if (c == 'd' && canMove( 1,0)) x++;
            if (c == 'x' && canMove( 0,1)) y++;
            if (c == 'w') {
                if (canMove(0, 0, true)) rotateBlock();
                else if (canMove(1, 0, true)) { x++; rotateBlock(); }
                else if (canMove(-1, 0, true)) { x--; rotateBlock(); }
                else if (canMove(2, 0, true)) { x += 2; rotateBlock(); }
                else if (canMove(-2, 0, true)) { x -= 2; rotateBlock(); }
            }
            if (c == 'q') quit = true;
            dirty = true;
        }

        // trong luc theo thoi gian, toc do lay tu speed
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
        if (dirty) draw();                  // chi ve khi co thay doi
        Sleep(10);                          // nghi ngan de do ngon CPU
    }
    return 0;
}