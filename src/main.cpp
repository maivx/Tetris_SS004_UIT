int speed = 500;
const int SPEED_STEP = 40;
const int SPEED_MIN  = 80;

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
