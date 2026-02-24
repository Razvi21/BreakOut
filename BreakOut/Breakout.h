#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <string>

class Mesh;

namespace m1
{
    class Tema1;

    class Breakout
    {
    public:
        Breakout();
        ~Breakout();

        void Init();
        void ResetRound();
        void Update(Tema1* app, float dt);
        void Render(Tema1* app);
        void OnInputUpdate(float dt, bool leftHeld, bool rightHeld);
        void OnKeyPress(int key);
        void OnWindowResize(Tema1* app, int width, int height);
        bool IsFinished() const { return state != State::RUNNING; }
        void SetShip(const std::vector<glm::ivec2>& cells, const glm::ivec4& bounds);


    private:
        float baseBallSpeed;
        float ballSpeed;
        std::vector<glm::ivec2> shipLocal;
        glm::vec2 shipPos;
        float shipCellSize = 28.f;
        float shipWidth = 0.f;
        float shipHeight = 0.f;

        enum class State { RUNNING, WON, LOST };
        State state = State::RUNNING;

        bool printedEndMessage = false;

        glm::vec3 HpColor(int hp) const;
        Mesh* MeshForHp(int hp) const;

        bool CircleAabb(const glm::vec2& c, float r,
            const glm::vec2& bPos, const glm::vec2& bSize,
            glm::vec2& outNormal) const;
        float Clamp(float x, float a, float b) const;

        struct Paddle { glm::vec2 pos, size; float speed; };
        struct Ball { glm::vec2 pos, vel; float radius; bool stuck; };
        struct Brick {
            glm::vec2 pos, size;
            int hp;
            bool alive;
            bool breaking;
            float breakT;
            glm::vec3 color;
        };

        Paddle paddle;
        Ball ball;
        std::vector<Brick> bricks;

        int lives;
        int score;

        glm::vec2 baseRes;
        float wallPadding;

        Mesh* meshWhite;
        Mesh* meshBall;
        Mesh* meshLife;

        Mesh* meshHp1;
        Mesh* meshHp2;
        Mesh* meshHp3;
        Mesh* meshHp4;
        Mesh* meshHp5;

        void BuildBricks();
        Mesh* CreateColoredSquare(const std::string& name, const glm::vec3& color);
        Mesh* CreateCircle(const std::string& name, const glm::vec3& color, int segments = 40);
        
    };
}
