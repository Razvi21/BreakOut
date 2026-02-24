#include "lab_m1/Tema1/Editor.h"
#include "lab_m1/Tema1/Tema1.h"

#include "core/gpu/mesh.h"
#include "core/gpu/vertex_format.h"
#include <GLFW/glfw3.h>

#include <vector>


using namespace std;

namespace m1
{


    static bool PointInRect(const glm::vec2& p, const glm::vec2& pos, float sz)
    {
        return p.x >= pos.x && p.x <= pos.x + sz &&
            p.y >= pos.y && p.y <= pos.y + sz;
    }
    static bool IsLeftButton(int button)
    {
        return button == 1 || button == GLFW_MOUSE_BUTTON_LEFT;
    }

    static bool IsRightButton(int button)
    {
        return button == 2 || button == GLFW_MOUSE_BUTTON_RIGHT;
    }

    
    Editor::Editor()
        : meshRed(nullptr), meshGreen(nullptr), meshBlue(nullptr), meshGray(nullptr), meshDark(nullptr),
        meshStartGreen(nullptr), meshStartRed(nullptr),
        resolution(0, 0),
        panelW(160.f), topBarH(60.f), padding(20.f),
        cellSize(28.f), cellGap(10.f),
        blueSize(28.f * 1.6f),
        gridOrigin(0, 0),
        hoverR(-1), hoverC(-1),
        blocksCount(0),
        mouseDown(false),
        dragPaintMode(true),
        lastCellR(-1), lastCellC(-1),
        startPos(0, 0),
        startSize(45.f)

    {
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                grid[r][c] = false;
    }


    Editor::~Editor() {}

    Mesh* Editor::CreateColoredSquare(const std::string& name, const glm::vec3& color)
    {
        vector<VertexFormat> vertices =
        {
            VertexFormat(glm::vec3(0, 0, 0), color),
            VertexFormat(glm::vec3(1, 0, 0), color),
            VertexFormat(glm::vec3(1, 1, 0), color),
            VertexFormat(glm::vec3(0, 1, 0), color),
        };

        vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };

        Mesh* mesh = new Mesh(name);
        mesh->InitFromData(vertices, indices);
        return mesh;
    }

    void Editor::CreateMeshes()
    {
        meshStartGreen = CreateArrow("start_green", glm::vec3(0, 1, 0));
        meshStartRed = CreateArrow("start_red", glm::vec3(1, 0, 0));
        meshRed = CreateColoredSquare("editor_red", glm::vec3(1.f, 0.f, 0.f));
        meshGreen = CreateColoredSquare("editor_green", glm::vec3(0.f, 1.f, 0.f));
        meshBlue = CreateColoredSquare("editor_blue", glm::vec3(0.2f, 0.55f, 1.f));
        meshGray = CreateColoredSquare("editor_gray", glm::vec3(0.75f, 0.75f, 0.75f));
        meshDark = CreateColoredSquare("editor_dark", glm::vec3(0.08f, 0.08f, 0.08f));
    }

    void Editor::Init()
    {
        CreateMeshes();
    }

    Mesh* Editor::CreateArrow(const std::string& name, const glm::vec3& color)
    {
        std::vector<VertexFormat> vertices =
        {
            {{0.0f, 0.25f, 0}, color},
            {{0.6f, 0.25f, 0}, color},
            {{0.6f, 0.75f, 0}, color},
            {{0.0f, 0.75f, 0}, color},

            {{0.6f, 0.10f, 0}, color},
            {{1.0f, 0.50f, 0}, color},
            {{0.6f, 0.90f, 0}, color},
        };

        std::vector<unsigned int> indices =
        {
            0, 1, 2, 0, 2, 3,
            4, 5, 6
        };

        Mesh* mesh = new Mesh(name);
        mesh->InitFromData(vertices, indices);
        return mesh;
    }



    void Editor::Render(Tema1* app)
    {
        resolution = glm::vec2(1280.f, 720.f);

        glClearColor(0.03f, 0.03f, 0.03f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);

        {
            float lineW = 2.f;
            glm::mat3 model(1);
            model[0][0] = lineW;
            model[1][1] = resolution.y;
            model[2][0] = panelW - lineW * 0.5f;
            model[2][1] = 0.f;
            app->Draw2D(meshRed, model);
        }

        {
            toolSize = 45.f;
            float x = panelW - toolSize - 20.f;
            float y = 310.f;

            toolPos = glm::vec2(x, y);

            glm::mat3 model(1);
            model[0][0] = toolSize;
            model[1][1] = toolSize;
            model[2][0] = x;
            model[2][1] = y;

            app->Draw2D(meshGray, model);
        }

        {
            int remaining = 10 - blocksCount;
            if (remaining < 0) remaining = 0;


            int blocks = remaining;
            float sq = 45.f;
            float gap = 10.f;

            float startX = panelW + padding;
            float y = resolution.y - topBarH + (topBarH - sq) * 0.5f;

            for (int i = 0; i < blocks; i++) {
                glm::mat3 model(1);
                model[0][0] = sq;
                model[1][1] = sq;
                model[2][0] = startX + i * (sq + gap);
                model[2][1] = y;
                app->Draw2D(meshGreen, model);
            }
        }

        {
            const int cols = 17;
            const int rows = 9;

            blueSize = cellSize * 1.6f;

            float gridX = panelW + padding;
            float gridY = padding;
            float gridW = resolution.x - gridX - padding;
            float gridH = resolution.y - topBarH - 2.f * padding;

            float usedW = cols * blueSize + (cols - 1) * cellGap;
            float usedH = rows * blueSize + (rows - 1) * cellGap;

            float offsetX = gridX + (gridW - usedW) * 0.5f;
            float offsetY = gridY + (gridH - usedH) * 0.5f;

            gridOrigin = glm::vec2(offsetX, offsetY);

            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    float x0 = offsetX + c * (blueSize + cellGap);
                    float y0 = offsetY + (rows - 1 - r) * (blueSize + cellGap);

                    bool filled = grid[r][c];

                    float s = filled ? (blueSize + cellGap) : blueSize;

                    float px = filled ? (x0 - cellGap * 0.5f) : x0;
                    float py = filled ? (y0 - cellGap * 0.5f) : y0;

                    glm::mat3 model(1);
                    model[0][0] = s;
                    model[1][1] = s;
                    model[2][0] = px;
                    model[2][1] = py;

                    app->Draw2D(filled ? meshGray : meshBlue, model);
                }
            }


        }
        {
            startSize = 45.f;
            startPos = glm::vec2(resolution.x - padding - startSize,
                resolution.y - topBarH + (topBarH - startSize) * 0.5f);


            glm::mat3 model(1);
            model[0][0] = startSize;
            model[1][1] = startSize;
            model[2][0] = startPos.x;
            model[2][1] = startPos.y;

            bool isRed = false;
            if (blocksCount > 10) isRed = true;
            if (blocksCount >= 1 && !IsConnected()) isRed = true;

            app->Draw2D(isRed ? meshStartRed : meshStartGreen, model);
        }


        if (dragging) {
            float s = blueSize + cellGap;

            glm::mat3 m(1);
            m[0][0] = s;
            m[1][1] = s;
            m[2][0] = mouseUi.x - s * 0.5f;
            m[2][1] = mouseUi.y - s * 0.5f;

            app->Draw2D(meshGray, m);
        }

        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);


    }
    bool Editor::PickCell(const glm::vec2& p, int& outR, int& outC) const
    {
        for (int r = 0; r < ROWS; r++) {
            for (int c = 0; c < COLS; c++) {
                float x0 = gridOrigin.x + c * (blueSize + cellGap);
                float y0 = gridOrigin.y + (ROWS - 1 - r) * (blueSize + cellGap);

                if (p.x >= x0 && p.x <= x0 + blueSize &&
                    p.y >= y0 && p.y <= y0 + blueSize) {
                    outR = r; outC = c;
                    return true;
                }
            }
        }
        return false;
    }

    bool Editor::IsConnected() const
    {
        if (blocksCount == 0) return false;

        int sr = -1, sc = -1;
        for (int r = 0; r < ROWS && sr == -1; r++) {
            for (int c = 0; c < COLS; c++) {
                if (grid[r][c]) { sr = r; sc = c; break; }
            }
        }

        bool vis[ROWS][COLS] = {};
        std::vector<std::pair<int, int>> q;
        q.push_back(std::make_pair(sr, sc));
        vis[sr][sc] = true;

        int visited = 0;
        int head = 0;

        while (head < (int)q.size()) {
            int r = q[head].first;
            int c = q[head].second;
            head++;
            visited++;
            const int dr[4] = { -1, 1, 0, 0 };
            const int dc[4] = { 0, 0, -1, 1 };

            for (int k = 0; k < 4; k++) {
                int nr = r + dr[k];
                int nc = c + dc[k];

                if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS) continue;
                if (!grid[nr][nc] || vis[nr][nc]) continue;

                vis[nr][nc] = true;
                q.push_back(std::make_pair(nr, nc));
            }
        }

        return visited == blocksCount;
    }

    bool Editor::IsShipValid() const
    {
        if (blocksCount < 1) return false;
        if (blocksCount > 10) return false;
        return IsConnected();
    }

    void Editor::OnMouseMove(Tema1* app, int mouseX, int mouseY)
    {
        mouseUi = app->ScreenToUi(mouseX, mouseY);
    }

    void Editor::OnMouseBtnPress(Tema1* app, int mouseX, int mouseY, int button)
    {
        glm::vec2 p = app->ScreenToUi(mouseX, mouseY);
        mouseUi = p;

        if (button == 1) {
            if (p.x >= toolPos.x && p.x <= toolPos.x + toolSize &&
                p.y >= toolPos.y && p.y <= toolPos.y + toolSize) {
                dragging = true;
                return;
            }
        }

        if (button == 2) {
            int r, c;
            if (PickCell(p, r, c) && grid[r][c]) {
                grid[r][c] = false;
                blocksCount--;
            }
            return;
        }
    }


    void Editor::OnMouseBtnRelease(Tema1* app, int mouseX, int mouseY, int button)
    {
        if (button != 1) return;

        glm::vec2 p = app->ScreenToUi(mouseX, mouseY);
        mouseUi = p;

        if (!dragging) return;
        dragging = false;

        int r, c;
        if (!PickCell(p, r, c)) return;

        if (!grid[r][c] && blocksCount < 10) {
            grid[r][c] = true;
            blocksCount++;
        }
    }

    bool Editor::IsStartGreen() const
    {
        if (blocksCount < 1) return false;
        if (blocksCount > 10) return false;
        if (!IsConnected()) return false;
        return true;
    }


    bool Editor::IsStartClicked(const glm::vec2& pUi) const
    {
        return (pUi.x >= startPos.x && pUi.x <= startPos.x + startSize &&
            pUi.y >= startPos.y && pUi.y <= startPos.y + startSize);
    }


    std::vector<glm::ivec2> Editor::GetShipCells() const
    {
        std::vector<glm::ivec2> cells;
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                if (grid[r][c]) cells.push_back(glm::ivec2(c, r));

        return cells;
    }

    glm::ivec4 Editor::GetShipBounds() const
    {
        int minC = 999, minR = 999, maxC = -1, maxR = -1;

        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                if (grid[r][c]) {
                    minC = std::min(minC, c); maxC = std::max(maxC, c);
                    minR = std::min(minR, r); maxR = std::max(maxR, r);
                }

        if (maxC == -1) return glm::ivec4(0, 0, 0, 0);
        return glm::ivec4(minC, minR, maxC, maxR);
    }


}

