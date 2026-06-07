#define _CRT_SECURE_NO_WARNINGS

#include <GL/glut.h>
#include <math.h>
#include <vector>
#include <stdio.h>

// --- 게임 상태 및 변수 ---
bool isFired = false;
bool gameOver = false;
bool gameClear = false;
int score = 0;
int lives = 5;
int currentStage = 1;

float ball_x = 0.0f;
float ball_y = -75.0f;
float ball_vx = 0.0f;
float ball_vy = 0.0f;
const float gravity = 0.045f;
const float ball_radius = 3.5f;

// --- 구조체 정의 ---
struct Brick {
    float x, y, width, height;
    float r, g, b;
    int scoreValue;
    int hp;
    bool active;

    // 4스테이지 공전 기믹
    bool isRotating;
    float cx, cy;
    float angle;
    float dist;
    float rotSpeed;
};

struct TriBumper {
    float x, y, radius, angle, rotSpeed;
};

struct PopBumper {
    float x, y, radius;
    int scoreValue;
};

struct Wall {
    float x1, y1, x2, y2;
};

// [신규] 좌우로 왔다 갔다 하는 움직이는 벽 구조체
struct MovingWall {
    float x1, y1, x2, y2;
    float minX, maxX;
    float speed;
    float dir;
};

std::vector<Brick> bricks;
std::vector<TriBumper> triBumpers;
std::vector<PopBumper> popBumpers;
std::vector<Wall> outerWalls;
std::vector<Wall> innerWalls;
std::vector<MovingWall> movingWalls; // 동적 장애물

float redLineX1, redLineX2, redLineY;

// --- 물리 연산 함수 ---
void reflect(float nx, float ny) {
    float len = sqrtf(nx * nx + ny * ny);
    if (len > 0.0001f) { nx /= len; ny /= len; }

    float dot = ball_vx * nx + ball_vy * ny;
    if (dot < 0.0f) {
        ball_vx -= 2.0f * dot * nx;
        ball_vy -= 2.0f * dot * ny;
    }
}

bool checkLineCollision(float px, float py, float r, float x1, float y1, float x2, float y2, float& nx, float& ny, float& overlap) {
    float l2 = (x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1);
    if (l2 == 0.0f) return false;

    float t = ((px - x1) * (x2 - x1) + (py - y1) * (y2 - y1)) / l2;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    float projX = x1 + t * (x2 - x1);
    float projY = y1 + t * (y2 - y1);

    float dx = px - projX;
    float dy = py - projY;
    float dist = sqrtf(dx * dx + dy * dy);

    if (dist < r) {
        if (dist > 0.0001f) { nx = dx / dist; ny = dy / dist; }
        else { nx = -(y2 - y1) / sqrtf(l2); ny = (x2 - x1) / sqrtf(l2); }
        overlap = r - dist;
        return true;
    }
    return false;
}

void addBrickRow(float y, int count, float r, float g, float b, int scoreVal, int hp) {
    float spacing = 18.0f;
    float startX = -(count - 1) * (spacing / 2.0f);
    for (int i = 0; i < count; i++) {
        bricks.push_back({ startX + i * spacing, y, 16.0f, 9.0f, r, g, b, scoreVal, hp, true, false, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f });
    }
}

// --- 동적 스테이지 생성 시스템 ---
void initStage(int stage) {
    bricks.clear(); triBumpers.clear(); popBumpers.clear();
    outerWalls.clear(); innerWalls.clear(); movingWalls.clear();

    isFired = false;
    ball_x = 0.0f; ball_y = -75.0f; ball_vx = 0.0f; ball_vy = 0.0f;

    float colors[4][3] = {
        {1.0f, 0.3f, 0.4f}, {1.0f, 0.6f, 0.2f},
        {1.0f, 0.9f, 0.2f}, {0.3f, 0.9f, 0.4f}
    };

    if (stage == 1) {
        redLineX1 = -40; redLineX2 = 40; redLineY = 80;
        outerWalls.push_back({ 40, 80, 80, 0 });
        outerWalls.push_back({ 80, 0, 40, -80 });
        outerWalls.push_back({ 40, -80, -40, -80 });
        outerWalls.push_back({ -40, -80, -80, 0 });
        outerWalls.push_back({ -80, 0, -40, 80 });

        addBrickRow(60, 4, colors[0][0], colors[0][1], colors[0][2], 10, 1);
        addBrickRow(48, 5, colors[1][0], colors[1][1], colors[1][2], 20, 1);
        addBrickRow(36, 6, colors[2][0], colors[2][1], colors[2][2], 30, 1);
        addBrickRow(24, 7, colors[3][0], colors[3][1], colors[3][2], 50, 1);

        popBumpers.push_back({ -25.0f, 10.0f, 8.0f, 15 });
        popBumpers.push_back({ 25.0f, 10.0f, 8.0f, 15 });
    }
    else if (stage == 2) {
        redLineX1 = -40; redLineX2 = 40; redLineY = 80;
        outerWalls.push_back({ 40, 80, 70, 40 });
        outerWalls.push_back({ 70, 40, 70, -40 });
        outerWalls.push_back({ 70, -40, 40, -80 });
        outerWalls.push_back({ 40, -80, -40, -80 });
        outerWalls.push_back({ -40, -80, -70, -40 });
        outerWalls.push_back({ -70, -40, -70, 40 });
        outerWalls.push_back({ -70, 40, -40, 80 });

        addBrickRow(60, 4, colors[0][0], colors[0][1], colors[0][2], 10, 2);
        addBrickRow(48, 5, colors[1][0], colors[1][1], colors[1][2], 20, 2);
        addBrickRow(36, 6, colors[2][0], colors[2][1], colors[2][2], 30, 1);
        addBrickRow(24, 7, colors[3][0], colors[3][1], colors[3][2], 50, 1);

        triBumpers.push_back({ -15.0f,  10.0f, 7.5f, 0.0f, -4.0f });
        triBumpers.push_back({ 15.0f,  10.0f, 7.5f, 0.0f,  4.0f });
        triBumpers.push_back({ -30.0f, -30.0f, 7.5f, 0.0f,  4.0f });
        triBumpers.push_back({ 0.0f, -30.0f, 7.5f, 0.0f, -4.0f });
        triBumpers.push_back({ 30.0f, -30.0f, 7.5f, 0.0f,  4.0f });
    }
    else if (stage == 3) {
        redLineX1 = -70; redLineX2 = 70; redLineY = 80;
        outerWalls.push_back({ 70, 80, 30, -80 });
        outerWalls.push_back({ 30, -80, -30, -80 });
        outerWalls.push_back({ -30, -80, -70, 80 });

        addBrickRow(60, 7, colors[0][0], colors[0][1], colors[0][2], 10, 1);
        addBrickRow(48, 5, colors[1][0], colors[1][1], colors[1][2], 20, 1);
        addBrickRow(36, 3, colors[2][0], colors[2][1], colors[2][2], 30, 2);

        triBumpers.push_back({ -20.0f, -10.0f, 9.0f, 0.0f,  4.0f });
        triBumpers.push_back({ 20.0f, -10.0f, 9.0f, 0.0f, -4.0f });

        // [신규] 3스테이지 중앙을 왔다 갔다 하는 일자 막대 추가
        // 길이 30(-15~15), 중심이 -25~25 구간을 왕복
        movingWalls.push_back({ -15.0f, 15.0f, 15.0f, 15.0f, -25.0f, 25.0f, 2.5f, 1.0f });
    }
    else if (stage == 4) {
        redLineX1 = -50; redLineX2 = 50; redLineY = 80;
        outerWalls.push_back({ 50, 80, 15, 0 });
        outerWalls.push_back({ 15, 0, 50, -80 });
        outerWalls.push_back({ 50, -80, -50, -80 });
        outerWalls.push_back({ -50, -80, -15, 0 });
        outerWalls.push_back({ -15, 0, -50, 80 });

        int outerCount = 12;
        float cx = 0.0f, cy = 45.0f;
        for (int i = 0; i < outerCount; i++) {
            float angle = i * (360.0f / outerCount);
            float rad = angle * 3.14159f / 180.0f;
            bricks.push_back({
                cx + cosf(rad) * 22.0f, cy + sinf(rad) * 22.0f,
                16.0f, 9.0f,
                colors[1][0], colors[1][1], colors[1][2], 20, 1, true,
                true, cx, cy, angle, 22.0f, 1.5f
                });
        }

        int innerCount = 6;
        for (int i = 0; i < innerCount; i++) {
            float angle = i * (360.0f / innerCount);
            float rad = angle * 3.14159f / 180.0f;
            bricks.push_back({
                cx + cosf(rad) * 9.0f, cy + sinf(rad) * 9.0f,
                16.0f, 9.0f,
                colors[3][0], colors[3][1], colors[3][2], 50, 2, true,
                true, cx, cy, angle, 9.0f, -2.5f
                });
        }
    }
    else if (stage == 5) {
        redLineX1 = -40; redLineX2 = 40; redLineY = 80;
        outerWalls.push_back({ 40, 80, 70, 40 });
        outerWalls.push_back({ 70, 40, 30, 0 });
        outerWalls.push_back({ 30, 0, 70, -40 });
        outerWalls.push_back({ 70, -40, 30, -80 });
        outerWalls.push_back({ 30, -80, -30, -80 });
        outerWalls.push_back({ -30, -80, -70, -40 });
        outerWalls.push_back({ -70, -40, -30, 0 });
        outerWalls.push_back({ -30, 0, -70, 40 });
        outerWalls.push_back({ -70, 40, -40, 80 });

        addBrickRow(60, 3, colors[0][0], colors[0][1], colors[0][2], 10, 2);
        addBrickRow(48, 5, colors[1][0], colors[1][1], colors[1][2], 20, 2);
        addBrickRow(36, 3, colors[2][0], colors[2][1], colors[2][2], 30, 2);

        innerWalls.push_back({ -30.0f, 25.0f, 30.0f, 25.0f });
        triBumpers.push_back({ 0.0f, -20.0f, 12.0f, 0.0f, 5.0f });
    }
}

void initGame() {
    score = 0; lives = 5; currentStage = 5;
    gameOver = false; gameClear = false;
    initStage(currentStage);
}

void init() {
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-100, 100, -100, 100);
    initGame();
}

void drawText(float x, float y, const char* text, void* font = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y);
    for (int i = 0; text[i] != '\0'; i++) glutBitmapCharacter(font, text[i]);
}

// --- 렌더링 함수들 ---
void drawBoundaries() {
    glLineWidth(5.0f);
    glColor3f(0.2f, 0.8f, 1.0f);
    glBegin(GL_LINES);
    for (const auto& w : outerWalls) {
        glVertex2f(w.x1, w.y1);
        glVertex2f(w.x2, w.y2);
    }
    glEnd();

    glColor3f(1.0f, 0.2f, 0.3f);
    glBegin(GL_LINES);
    glVertex2f(redLineX1, redLineY);
    glVertex2f(redLineX2, redLineY);
    glEnd();
}

void drawInnerWalls() {
    glLineWidth(5.0f);
    glColor3f(0.8f, 0.2f, 0.8f);
    glBegin(GL_LINES);
    for (const auto& w : innerWalls) {
        glVertex2f(w.x1, w.y1); glVertex2f(w.x2, w.y2);
    }
    glEnd();
}

// [신규] 움직이는 일자 막대 렌더링
void drawMovingWalls() {
    glLineWidth(6.0f);
    glColor3f(1.0f, 0.5f, 0.0f); // 네온 오렌지색
    glBegin(GL_LINES);
    for (const auto& mw : movingWalls) {
        glVertex2f(mw.x1, mw.y1);
        glVertex2f(mw.x2, mw.y2);
    }
    glEnd();
}

void drawBricks() {
    for (const auto& b : bricks) {
        if (b.active) {
            float hw = b.width / 2.0f, hh = b.height / 2.0f;
            float r = b.r, g = b.g, color_b = b.b;

            if (b.hp == 2) { r = 0.8f; g = 0.8f; color_b = 0.9f; }

            glBegin(GL_QUADS);
            glColor3f(r * 0.4f, g * 0.4f, color_b * 0.4f);
            glVertex2f(b.x - hw, b.y - hh); glVertex2f(b.x + hw, b.y - hh);
            glColor3f(r, g, color_b);
            glVertex2f(b.x + hw, b.y + hh); glVertex2f(b.x - hw, b.y + hh);
            glEnd();

            glColor3f(0.05f, 0.05f, 0.1f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(b.x - hw, b.y - hh); glVertex2f(b.x + hw, b.y - hh);
            glVertex2f(b.x + hw, b.y + hh); glVertex2f(b.x - hw, b.y + hh);
            glEnd();
        }
    }
}

void drawTriBumpers() {
    for (const auto& tb : triBumpers) {
        glPushMatrix();
        glTranslatef(tb.x, tb.y, 0.0f);
        glRotatef(tb.angle, 0.0f, 0.0f, 1.0f);

        float sin60r = sqrtf(3.0f) / 2.0f * tb.radius;
        float r_half = tb.radius / 2.0f;

        glBegin(GL_TRIANGLES);
        glColor3f(0.8f, 0.2f, 1.0f);
        glVertex2f(0.0f, tb.radius);
        glColor3f(0.3f, 0.0f, 0.6f);
        glVertex2f(-sin60r, -r_half); glVertex2f(sin60r, -r_half);
        glEnd();

        glColor3f(1.0f, 0.5f, 1.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(0.0f, tb.radius); glVertex2f(-sin60r, -r_half); glVertex2f(sin60r, -r_half);
        glEnd();
        glPopMatrix();
    }
}

void drawPopBumpers() {
    for (const auto& pb : popBumpers) {
        glBegin(GL_TRIANGLE_FAN);
        glColor3f(0.8f, 1.0f, 1.0f);
        glVertex2f(pb.x, pb.y);
        glColor3f(0.0f, 0.6f, 0.8f);
        for (int j = 0; j <= 360; j += 10) {
            float rad = j * 3.14159f / 180.0f;
            glVertex2f(pb.x + cosf(rad) * pb.radius, pb.y + sinf(rad) * pb.radius);
        }
        glEnd();

        glColor3f(0.0f, 1.0f, 1.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < 360; j += 10) {
            float rad = j * 3.14159f / 180.0f;
            glVertex2f(pb.x + cosf(rad) * pb.radius, pb.y + sinf(rad) * pb.radius);
        }
        glEnd();
    }
}

void drawBall() {
    if (gameOver || gameClear) return;
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0f, 1.0f, 1.0f);
    glVertex2f(ball_x, ball_y);
    glColor3f(1.0f, 0.8f, 0.1f);
    for (int i = 0; i <= 360; i += 10) {
        float rad = i * 3.14159f / 180.0f;
        glVertex2f(ball_x + cosf(rad) * ball_radius, ball_y + sinf(rad) * ball_radius);
    }
    glEnd();
}

void drawUI() {
    glColor3f(1.0f, 1.0f, 1.0f);
    char scoreStr[30], livesStr[30], stageStr[30];
    sprintf(scoreStr, "Score: %d", score);
    sprintf(livesStr, "Lives: %d", lives);
    sprintf(stageStr, "Stage: %d / 5", currentStage);

    drawText(-90.0f, 90.0f, scoreStr);
    drawText(-90.0f, 82.0f, stageStr, GLUT_BITMAP_HELVETICA_12);
    drawText(60.0f, 90.0f, livesStr);

    if (gameOver) {
        glColor3f(1.0f, 0.2f, 0.3f);
        drawText(-30.0f, 10.0f, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.8f, 0.8f, 0.8f);
        drawText(-45.0f, -5.0f, "Press SPACE to Restart", GLUT_BITMAP_HELVETICA_18);
    }
    else if (gameClear) {
        glColor3f(0.2f, 0.8f, 1.0f);
        drawText(-35.0f, 10.0f, "YOU WIN !!", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.8f, 0.8f, 0.8f);
        drawText(-45.0f, -5.0f, "Press SPACE to Restart", GLUT_BITMAP_HELVETICA_18);
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawBoundaries();
    drawInnerWalls();
    drawMovingWalls(); // 움직이는 막대 렌더링
    drawPopBumpers();
    drawTriBumpers();
    drawBricks();
    drawBall();
    drawUI();
    glutSwapBuffers();
}

// --- 게임 로직 ---
void checkStageClear() {
    bool allCleared = true;
    for (const auto& b : bricks) {
        if (b.active) { allCleared = false; break; }
    }
    if (allCleared && !gameOver) {
        lives += 5;

        if (currentStage < 5) {
            currentStage++;
            initStage(currentStage);
        }
        else {
            gameClear = true;
        }
    }
}

void update(int value) {
    if (!gameOver && !gameClear) {
        // 삼각형 범퍼 회전
        for (auto& tb : triBumpers) {
            tb.angle += tb.rotSpeed;
            if (tb.angle >= 360.0f) tb.angle -= 360.0f;
            else if (tb.angle <= -360.0f) tb.angle += 360.0f;
        }

        // 회전하는 벽돌 궤도 업데이트
        for (auto& b : bricks) {
            if (b.active && b.isRotating) {
                b.angle += b.rotSpeed;
                if (b.angle >= 360.0f) b.angle -= 360.0f;
                else if (b.angle < 0.0f) b.angle += 360.0f;
                float rad = b.angle * 3.14159f / 180.0f;

                b.x = b.cx + cosf(rad) * b.dist;
                b.y = b.cy + sinf(rad) * b.dist;
            }
        }

        // [신규] 움직이는 막대 위치 실시간 업데이트
        for (auto& mw : movingWalls) {
            mw.x1 += mw.speed * mw.dir;
            mw.x2 += mw.speed * mw.dir;

            float cx = (mw.x1 + mw.x2) / 2.0f;
            if (cx > mw.maxX || cx < mw.minX) {
                mw.dir *= -1.0f; // 최대/최소 도달 시 방향 반전
            }
        }
    }

    if (isFired && !gameOver && !gameClear) {
        int SUB_STEPS = 4;
        float step_gravity = gravity / SUB_STEPS;

        for (int step = 0; step < SUB_STEPS; step++) {
            ball_vy += step_gravity;

            float speed = sqrtf(ball_vx * ball_vx + ball_vy * ball_vy);
            const float MAX_SPEED = 5.0f;
            if (speed > MAX_SPEED) {
                ball_vx = (ball_vx / speed) * MAX_SPEED;
                ball_vy = (ball_vy / speed) * MAX_SPEED;
            }

            ball_x += ball_vx / SUB_STEPS;
            ball_y += ball_vy / SUB_STEPS;

            float nx, ny, overlap;
            const float PUSH = 0.05f;

            // 내부 고정 장벽 충돌
            for (const auto& w : innerWalls) {
                if (checkLineCollision(ball_x, ball_y, ball_radius, w.x1, w.y1, w.x2, w.y2, nx, ny, overlap)) {
                    reflect(nx, ny);
                    ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                }
            }

            // [신규] 움직이는 막대 정밀 충돌 연산
            for (const auto& mw : movingWalls) {
                if (checkLineCollision(ball_x, ball_y, ball_radius, mw.x1, mw.y1, mw.x2, mw.y2, nx, ny, overlap)) {
                    reflect(nx, ny);
                    ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                }
            }

            // 외곽 벽 충돌 검사
            for (const auto& w : outerWalls) {
                if (checkLineCollision(ball_x, ball_y, ball_radius, w.x1, w.y1, w.x2, w.y2, nx, ny, overlap)) {
                    reflect(nx, ny);
                    ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                }
            }

            // 데드라인 처리
            if (ball_y + ball_radius >= redLineY && ball_x >= redLineX1 && ball_x <= redLineX2) {
                lives--; isFired = false;
                if (lives <= 0) gameOver = true;
                else { ball_x = 0.0f; ball_y = -75.0f; ball_vx = 0.0f; ball_vy = 0.0f; }
                break;
            }

            // 회전 범퍼 충돌
            for (auto& tb : triBumpers) {
                float rad = tb.angle * 3.14159f / 180.0f;
                float s = sinf(rad), c = cosf(rad);
                float tr = tb.radius;
                float sin60r = 0.8660254f * tr;
                float r_half = tr * 0.5f;

                float w0x = tb.x + (0.0f * c - tr * s), w0y = tb.y + (0.0f * s + tr * c);
                float w1x = tb.x + (-sin60r * c - (-r_half) * s), w1y = tb.y + (-sin60r * s + (-r_half) * c);
                float w2x = tb.x + (sin60r * c - (-r_half) * s), w2y = tb.y + (sin60r * s + (-r_half) * c);

                if (checkLineCollision(ball_x, ball_y, ball_radius, w0x, w0y, w1x, w1y, nx, ny, overlap) ||
                    checkLineCollision(ball_x, ball_y, ball_radius, w1x, w1y, w2x, w2y, nx, ny, overlap) ||
                    checkLineCollision(ball_x, ball_y, ball_radius, w2x, w2y, w0x, w0y, nx, ny, overlap)) {

                    float cx = tb.x, cy = tb.y;
                    if (nx * (ball_x - cx) + ny * (ball_y - cy) < 0) { nx = -nx; ny = -ny; }
                    reflect(nx, ny);
                    ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                }
            }

            // 팝 범퍼 충돌
            for (const auto& pb : popBumpers) {
                float dx = ball_x - pb.x, dy = ball_y - pb.y;
                float dist = sqrtf(dx * dx + dy * dy);
                if (dist < pb.radius + ball_radius) {
                    nx = dx / dist; ny = dy / dist;
                    reflect(nx, ny);
                    score += pb.scoreValue;
                    overlap = (pb.radius + ball_radius) - dist;
                    ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                }
            }

            // 벽돌 충돌 검사
            for (auto& b : bricks) {
                if (b.active) {
                    float minX = b.x - b.width / 2.0f, maxX = b.x + b.width / 2.0f;
                    float minY = b.y - b.height / 2.0f, maxY = b.y + b.height / 2.0f;

                    float closestX = ball_x;
                    if (closestX < minX) closestX = minX; else if (closestX > maxX) closestX = maxX;
                    float closestY = ball_y;
                    if (closestY < minY) closestY = minY; else if (closestY > maxY) closestY = maxY;

                    float dx = ball_x - closestX, dy = ball_y - closestY;
                    float dist = sqrtf(dx * dx + dy * dy);

                    if (dist < ball_radius) {
                        b.hp--;
                        if (b.hp <= 0) {
                            b.active = false;
                            score += b.scoreValue;
                            checkStageClear();
                        }
                        else {
                            score += 5;
                        }

                        nx = 0.0f; ny = 0.0f;
                        if (dist > 0.0001f) {
                            nx = dx / dist; ny = dy / dist;
                        }
                        else {
                            nx = (ball_x > b.x) ? 1.0f : -1.0f;
                            ny = (ball_y > b.y) ? 1.0f : -1.0f;
                        }
                        reflect(nx, ny);
                        overlap = ball_radius - dist;
                        ball_x += nx * (overlap + PUSH); ball_y += ny * (overlap + PUSH);
                        break;
                    }
                }
            }
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void specialKeys(int key, int x, int y) {
    if (!isFired && !gameOver && !gameClear) {
        if (key == GLUT_KEY_LEFT && ball_x > -25.0f) ball_x -= 4.0f;
        if (key == GLUT_KEY_RIGHT && ball_x < 25.0f) ball_x += 4.0f;
    }
}

void keyboard(unsigned char key, int x, int y) {
    if (key == ' ') {
        if (gameOver || gameClear) initGame();
        else if (!isFired) {
            isFired = true;
            ball_vx = 0.0f;
            ball_vy = 0.8f;
        }
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(700, 700);
    glutCreateWindow("Anti-Gravity Pinball: Moving Wall Mechanics");
    init();
    glutDisplayFunc(display);
    glutSpecialFunc(specialKeys);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}