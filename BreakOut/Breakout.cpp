#include "lab_m1/Tema1/Breakout.h"
#include "lab_m1/Tema1/Tema1.h"
#include <iostream>

#include "core/gpu/mesh.h"
#include "core/gpu/vertex_format.h"
#include <ctime>

#include <cmath>

using namespace std;

namespace m1
{
    Breakout::Breakout()
        : lives(3), score(0),
        baseRes(1280.f, 720.f),
        wallPadding(40.f),
        meshWhite(nullptr), meshBall(nullptr), meshLife(nullptr),
        meshHp1(nullptr), meshHp2(nullptr), meshHp3(nullptr), meshHp4(nullptr), meshHp5(nullptr),
        state(State::RUNNING), printedEndMessage(false)
    {
        paddle.size = glm::vec2(160.f, 18.f);
        paddle.speed = 520.f;
        paddle.pos = glm::vec2(0.f);
        baseBallSpeed = 420.f;
        ballSpeed = baseBallSpeed;
        ball.radius = 10.f;
        ball.pos = glm::vec2(0.f);
        ball.vel = glm::vec2(0.f);
        ball.stuck = true;

    }

    Breakout::~Breakout() {}

    Mesh* Breakout::CreateColoredSquare(const std::string& name, const glm::vec3& color)
    {
        std::vector<VertexFormat> vertices =
        {
            VertexFormat(glm::vec3(0, 0, 0), color),
            VertexFormat(glm::vec3(1, 0, 0), color),
            VertexFormat(glm::vec3(1, 1, 0), color),
            VertexFormat(glm::vec3(0, 1, 0), color),
        };

        std::vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };

        Mesh* mesh = new Mesh(name);
        mesh->InitFromData(vertices, indices);
        return mesh;
    }

    Mesh* Breakout::CreateCircle(const std::string& name, const glm::vec3& color, int segments)
    {
        std::vector<VertexFormat> v;
        std::vector<unsigned int> idx;

        v.emplace_back(glm::vec3(0.f, 0.f, 0.f), color);

        for (int i = 0; i <= segments; i++) {
            float a = (float)i / (float)segments * 2.f * (float)M_PI;
            v.emplace_back(glm::vec3(cosf(a), sinf(a), 0.f), color);
        }

        for (int i = 1; i <= segments; i++) {
            idx.push_back(0);
            idx.push_back(i);
            idx.push_back(i + 1);
        }

        Mesh* mesh = new Mesh(name);
        mesh->InitFromData(v, idx);
        return mesh;
    }

    void Breakout::Init()
    {
        srand((unsigned)time(nullptr));
        meshWhite = CreateColoredSquare("b_white", glm::vec3(1, 1, 1));
        meshLife = CreateColoredSquare("b_life", glm::vec3(1, 0, 0));
        meshBall = CreateCircle("b_ball", glm::vec3(0.8f, 0.9f, 1.f), 40);
        meshHp1 = CreateColoredSquare("b_hp1", HpColor(1));
        meshHp2 = CreateColoredSquare("b_hp2", HpColor(2));
        meshHp3 = CreateColoredSquare("b_hp3", HpColor(3));
        meshHp4 = CreateColoredSquare("b_hp4", HpColor(4));
        meshHp5 = CreateColoredSquare("b_hp5", HpColor(5));
        state = State::RUNNING;
        printedEndMessage = false;

        lives = 3;
        score = 0;
        ballSpeed = baseBallSpeed;

        BuildBricks();
        ResetRound();
    }

    void Breakout::BuildBricks()
    {
        bricks.clear();

        const int cols = 12;
        const int rows = 5;

        glm::vec2 bSize(90.f, 28.f);
        float gap = 6.f;

        float totalW = cols * bSize.x + (cols - 1) * gap;
        float startX = (baseRes.x - totalW) * 0.5f;
        float startY = baseRes.y - 140.f;

        auto rowColor = [&](int r)->glm::vec3 {
            if (r == 0) return glm::vec3(0.75f, 0.35f, 0.10f);
            if (r == 1) return glm::vec3(1.00f, 0.65f, 0.00f);
            if (r == 2) return glm::vec3(1.00f, 0.00f, 0.00f);
            if (r == 3) return glm::vec3(0.00f, 1.00f, 0.00f);
            return glm::vec3(0.00f, 0.00f, 1.00f);
        };

        auto rowHp = [&](int r)->int {
            return rows - r;
        };

        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                Brick br;
                br.size = bSize;
                br.pos = glm::vec2(startX + c * (bSize.x + gap),startY - r * (bSize.y + gap));
                br.hp = rowHp(r);
                br.alive = true;

                br.breaking = false;
                br.breakT = 0.f;
                br.color = rowColor(r);

                bricks.push_back(br);
            }
        }
    }

    void Breakout::ResetRound()
    {
        paddle.pos = glm::vec2((baseRes.x - paddle.size.x) * 0.5f, 60.f);
        ballSpeed = baseBallSpeed;

        ball.stuck = true;
        ball.radius = 10.f;
        ball.vel = glm::vec2(0.f);

        ball.pos = glm::vec2(
            shipPos.x + shipWidth * 0.5f,
            shipPos.y + shipHeight + ball.radius + 1.f
        );
    }



    void Breakout::OnInputUpdate(float dt, bool leftHeld, bool rightHeld)
    {
        float dir = 0.f;
        if (leftHeld)  dir -= 1.f;
        if (rightHeld) dir += 1.f;

        if (state != State::RUNNING) return;

        shipPos.x += dir * paddle.speed * dt;

        if (shipPos.x < wallPadding) shipPos.x = wallPadding;
        if (shipPos.x + shipWidth > baseRes.x - wallPadding)
            shipPos.x = baseRes.x - wallPadding - shipWidth;

        if (ball.stuck) {
            ball.pos.x = shipPos.x + shipWidth * 0.5f;
            ball.pos.y = shipPos.y + shipHeight + ball.radius + 1.f;
        }
    }

    void Breakout::OnKeyPress(int key)
    {
        if (state != State::RUNNING) return;

        if (key == GLFW_KEY_SPACE && ball.stuck) {
            ball.stuck = false;

            float speed = baseBallSpeed;
            float sign = (rand() % 2 == 0) ? -1.f : 1.f;

            glm::vec2 dir = glm::normalize(glm::vec2(sign, 1.f));

            ball.vel = dir * speed;
        }

        if (key == GLFW_KEY_R && state != State::RUNNING) {
            Init();
            return;
        }
    }

    void Breakout::Update(Tema1* app, float dt)
    {
        if (state != State::RUNNING) return;
        if (ball.stuck) {
            return;
        }
        for (auto& br : bricks) {
            if (!br.breaking) continue;
            br.breakT += dt * 3.5f;
            if (br.breakT >= 1.f) {
                br.breakT = 1.f;
                br.alive = false;
                br.breaking = false;
            }
        }
        float speed = sqrtf(ball.vel.x * ball.vel.x + ball.vel.y * ball.vel.y);
        float maxStep = ball.radius * 0.5f;
        int steps = 1;
        if (speed > 1e-6f) {
            float dist = speed * dt;
            steps = (int)ceilf(dist / maxStep);
        }
        if (steps < 1) steps = 1;
        if (steps > 12) steps = 12;

        float stepDt = dt / (float)steps;

        for (int s = 0; s < steps; s++) {
            ball.pos += ball.vel * stepDt;

            if (ball.pos.x - ball.radius < wallPadding) {
                ball.pos.x = wallPadding + ball.radius;
                ball.vel.x = -ball.vel.x;
            }
            if (ball.pos.x + ball.radius > baseRes.x - wallPadding) {
                ball.pos.x = baseRes.x - wallPadding - ball.radius;
                ball.vel.x = -ball.vel.x;
            }
            if (ball.pos.y + ball.radius > baseRes.y - wallPadding) {
                ball.pos.y = baseRes.y - wallPadding - ball.radius;
                ball.vel.y = -ball.vel.y;
            }

            if (ball.pos.y + ball.radius < 0.f) {
                lives--;
                if (lives <= 0) { state = State::LOST; return; }
                ResetRound();
                return;
            }

            for (auto& cr : shipLocal) {
                glm::vec2 bPos = shipPos + glm::vec2(cr.x * shipCellSize, cr.y * shipCellSize);
                glm::vec2 bSize(shipCellSize, shipCellSize);

                glm::vec2 n;
                if (CircleAabb(ball.pos, ball.radius, bPos, bSize, n)) {

                    ball.pos += n * 1.0f;

                    float shipCenterX = shipPos.x + shipWidth * 0.5f;
                    float rel = (ball.pos.x - shipCenterX) / (shipWidth * 0.5f);
                    rel = Clamp(rel, -1.f, 1.f);

                    float sp = sqrtf(ball.vel.x * ball.vel.x + ball.vel.y * ball.vel.y);
                    if (sp < 1e-3f) sp = 420.f;

                    float maxAngle = 1.2f;
                    float ang = rel * maxAngle;

                    ball.vel.x = sp * sinf(ang);
                    ball.vel.y = fabsf(sp * cosf(ang));
                    break;
                }
            }

            bool brickHit = false;
            for (auto& br : bricks) {
                if (!br.alive || br.breaking || br.hp <= 0) continue;

                glm::vec2 n;
                if (!CircleAabb(ball.pos, ball.radius, br.pos, br.size, n))
                    continue;

                float closestX = Clamp(ball.pos.x, br.pos.x, br.pos.x + br.size.x);
                float closestY = Clamp(ball.pos.y, br.pos.y, br.pos.y + br.size.y);
                glm::vec2 p(closestX, closestY);
                glm::vec2 d = ball.pos - p;
                float dist2 = d.x * d.x + d.y * d.y;

                float push = 1.0f;
                if (dist2 > 1e-6f) {
                    float dist = sqrtf(dist2);
                    push = (ball.radius - dist) + 0.5f;
                }
                else {
                    push = ball.radius + 0.5f;
                }
                ball.pos += n * push;

                float dotvn = ball.vel.x * n.x + ball.vel.y * n.y;
                ball.vel = ball.vel - 2.f * dotvn * n;

                br.hp--;
                score += 1;

                ballSpeed += 4.5f;

                float curSpeed = sqrtf(ball.vel.x * ball.vel.x + ball.vel.y * ball.vel.y);
                if (curSpeed > 1e-6f) {
                    ball.vel *= (ballSpeed / curSpeed);
                }

                if (br.hp <= 0) {
                    br.hp = 0;
                    br.breaking = true;
                    br.breakT = 0.f;
                }
                else {
                    br.color = HpColor(br.hp);
                }

                brickHit = true;
                break;
            }

        }

        if (ball.pos.x - ball.radius < wallPadding) {
            ball.pos.x = wallPadding + ball.radius;
            ball.vel.x = -ball.vel.x;
        }
        if (ball.pos.x + ball.radius > baseRes.x - wallPadding) {
            ball.pos.x = baseRes.x - wallPadding - ball.radius;
            ball.vel.x = -ball.vel.x;
        }
        if (ball.pos.y + ball.radius > baseRes.y - wallPadding) {
            ball.pos.y = baseRes.y - wallPadding - ball.radius;
            ball.vel.y = -ball.vel.y;
        }

        if (ball.pos.y + ball.radius < 0.f) {
            lives--;
            if (lives <= 0) {
                state = State::LOST;
                return;
            }
            ResetRound();
            return;
        }

        {
            glm::vec2 n;
            bool hit = false;

            for (auto& cr : shipLocal) {
                glm::vec2 bPos = shipPos + glm::vec2(cr.x * shipCellSize, cr.y * shipCellSize);
                glm::vec2 bSize(shipCellSize, shipCellSize);

                if (CircleAabb(ball.pos, ball.radius, bPos, bSize, n)) {
                    ball.pos += n * 1.5f;

                    float shipCenterX = shipPos.x + shipWidth * 0.5f;
                    float rel = (ball.pos.x - shipCenterX) / (shipWidth * 0.5f);
                    rel = Clamp(rel, -1.f, 1.f);

                    float speed = sqrtf(ball.vel.x * ball.vel.x + ball.vel.y * ball.vel.y);
                    if (speed < 1e-3f) speed = 420.f;

                    float maxAngle = 1.2f;
                    float ang = rel * maxAngle;

                    ball.vel.x = speed * sinf(ang);
                    ball.vel.y = fabsf(speed * cosf(ang));

                    hit = true;
                    break;
                }
            }
        }

        for (auto& br : bricks) {
            if (!br.alive || br.breaking || br.hp <= 0) continue;

            glm::vec2 n(0.f, 0.f);

            if (!CircleAabb(ball.pos, ball.radius, br.pos, br.size, n))
                continue;

            if (fabsf(n.x) > fabsf(n.y)) ball.vel.x = -ball.vel.x;
            else                         ball.vel.y = -ball.vel.y;



            br.hp--;
            score += 1;

            if (br.hp <= 0) {
                br.hp = 0;
                br.breaking = true;
                br.breakT = 0.f;
            }
            else {
                br.color = HpColor(br.hp);
            }


            break;
        }

        bool anyAlive = false;
        for (const auto& br : bricks) {
            if (br.alive || br.breaking) {
                anyAlive = true;
                break;
            }
        }
        if (!anyAlive) {
            state = State::WON;
            return;
        }

    }


    void Breakout::Render(Tema1* app)
    {
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (state == State::WON || state == State::LOST) {
            if (state == State::WON) {
                app->DrawText("Ai castigat!", 470.f, 360.f, 60.f, glm::vec3(0.f, 1.f, 0.f));
            }
            else {
                app->DrawText("Ai pierdut!", 485.f, 360.f, 60.f, glm::vec3(1.f, 0.f, 0.f));
            }
            return;
        }

        for (auto& br : bricks) {
            if (!br.alive && !br.breaking) continue;

            float k = 1.f;
            if (br.breaking) k = 1.f - br.breakT;

            glm::vec2 center = br.pos + br.size * 0.5f;
            glm::vec2 size = br.size * k;
            glm::vec2 pos = center - size * 0.5f;

            glm::mat3 model(1);
            model[0][0] = size.x;
            model[1][1] = size.y;
            model[2][0] = pos.x;
            model[2][1] = pos.y;

            Mesh* m = MeshForHp(br.hp <= 0 ? 1 : br.hp);
            app->Draw2D(m, model);
        }

        for (auto& cr : shipLocal) {
            glm::vec2 p = shipPos + glm::vec2(cr.x * shipCellSize, cr.y * shipCellSize);

            glm::mat3 model(1);
            model[0][0] = shipCellSize;
            model[1][1] = shipCellSize;
            model[2][0] = p.x;
            model[2][1] = p.y;

            app->Draw2D(meshWhite, model);
        }

        {
            glm::mat3 model(1);
            model[0][0] = ball.radius;
            model[1][1] = ball.radius;
            model[2][0] = ball.pos.x;
            model[2][1] = ball.pos.y;
            app->Draw2D(meshBall, model);
        }

        for (int i = 0; i < lives; i++) {
            glm::mat3 model(1);
            model[0][0] = 18.f;
            model[1][1] = 18.f;
            model[2][0] = 40.f + i * 24.f;
            model[2][1] = baseRes.y - 40.f;
            app->Draw2D(meshLife, model);
        }
        std::string s = "Score: " + std::to_string(score);
        float y = baseRes.y - 15.f;
        float x = baseRes.x - 220.f;
        app->DrawText(s, x, y, 26.f, glm::vec3(1.f));

    }


    void Breakout::OnWindowResize(Tema1* app, int width, int height)
    {
        (void)app; (void)width; (void)height;
    }

    float Breakout::Clamp(float x, float a, float b) const
    {
        if (x < a) return a;
        if (x > b) return b;
        return x;
    }

    glm::vec3 Breakout::HpColor(int hp) const
    {
        if (hp <= 1) return glm::vec3(0.00f, 0.45f, 1.00f);
        if (hp == 2) return glm::vec3(0.00f, 1.00f, 0.00f);
        if (hp == 3) return glm::vec3(1.00f, 0.00f, 0.00f);
        if (hp == 4) return glm::vec3(0.65f, 0.00f, 0.85f);
        return glm::vec3(0.60f, 0.30f, 0.10f);
    }

    Mesh* Breakout::MeshForHp(int hp) const
    {
        if (hp <= 1) return meshHp1;
        if (hp == 2) return meshHp2;
        if (hp == 3) return meshHp3;
        if (hp == 4) return meshHp4;
        return meshHp5;
    }

    bool Breakout::CircleAabb(const glm::vec2& c, float r,
        const glm::vec2& bPos, const glm::vec2& bSize,
        glm::vec2& outNormal) const
    {
        float closestX = Clamp(c.x, bPos.x, bPos.x + bSize.x);
        float closestY = Clamp(c.y, bPos.y, bPos.y + bSize.y);

        glm::vec2 p(closestX, closestY);
        glm::vec2 d = c - p;

        float dist2 = d.x * d.x + d.y * d.y;
        if (dist2 > r * r) return false;

        if (dist2 < 1e-6f) {
            float leftPen = (c.x - bPos.x);
            float rightPen = (bPos.x + bSize.x - c.x);
            float downPen = (c.y - bPos.y);
            float upPen = (bPos.y + bSize.y - c.y);

            float m = leftPen;
            outNormal = glm::vec2(-1, 0);
            if (rightPen < m) { m = rightPen; outNormal = glm::vec2(1, 0); }
            if (downPen < m) { m = downPen;  outNormal = glm::vec2(0, -1); }
            if (upPen < m) { m = upPen;    outNormal = glm::vec2(0, 1); }
            return true;
        }

        float invLen = 1.0f / sqrtf(dist2);
        outNormal = d * invLen;
        return true;
    }
    void Breakout::SetShip(const std::vector<glm::ivec2>& cells, const glm::ivec4& bounds)
    {
        (void)bounds;
        shipLocal.clear();

        if (cells.empty()) return;

        int minC = 999, minR = 999, maxC = -999, maxR = -999;
        for (auto& cr : cells) {
            minC = std::min(minC, cr.x);
            minR = std::min(minR, cr.y);
            maxC = std::max(maxC, cr.x);
            maxR = std::max(maxR, cr.y);
        }

        for (auto& cr : cells) {
            int nx = cr.x - minC;
            int ny = (maxR - cr.y);
            shipLocal.push_back(glm::ivec2(nx, ny));
        }

        int w = (maxC - minC + 1);
        int h = (maxR - minR + 1);

        shipWidth = w * shipCellSize;
        shipHeight = h * shipCellSize;
        shipPos = glm::vec2((baseRes.x - shipWidth) * 0.5f, 60.f);

    }
}
