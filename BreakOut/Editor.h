#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

class Mesh;

namespace m1
{
    class Tema1;

    class Editor
    {
    public:
        Editor();
        ~Editor();

        bool IsStartGreen() const;
        bool IsStartClicked(const glm::vec2& pUi) const;
        void Init();
        void Render(Tema1* app);
        void OnMouseMove(Tema1* app, int mouseX, int mouseY);
        void OnMouseBtnPress(Tema1* app, int mouseX, int mouseY, int button);
        void OnMouseBtnRelease(Tema1* app, int mouseX, int mouseY, int button);
        std::vector<glm::ivec2> GetShipCells() const;
        glm::ivec4 GetShipBounds() const;


    private:
        Mesh* meshRed;
        Mesh* meshGreen;
        Mesh* meshBlue;
        Mesh* meshGray;
        Mesh* meshDark;

        Mesh* meshStartGreen;
        Mesh* meshStartRed;

        glm::vec2 resolution;

        float panelW;
        float topBarH;
        float padding;
        float cellSize;
        float cellGap;
        float blueSize;

        static const int COLS = 17;
        static const int ROWS = 9;

        bool grid[ROWS][COLS];
        int blocksCount;

        glm::vec2 gridOrigin;
        int hoverR, hoverC;
        bool mouseDown;
        bool dragPaintMode;
        int lastCellR, lastCellC;

        glm::vec2 startPos;
        float startSize;

        void CreateMeshes();
        Mesh* CreateColoredSquare(const std::string& name, const glm::vec3& color);
        Mesh* CreateArrow(const std::string& name, const glm::vec3& color);
        bool PickCell(const glm::vec2& p, int& outR, int& outC) const;
        bool IsShipValid() const;
        bool IsConnected() const;

        enum class Tool { SOLID };

        bool dragging = false;
        Tool selectedTool = Tool::SOLID;
        glm::vec2 mouseUi = glm::vec2(0.f);

        glm::vec2 toolPos = glm::vec2(0.f);
        float toolSize = 45.f;

    };
}
