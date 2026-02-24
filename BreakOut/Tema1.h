#pragma once

#include <string>
#include <vector>
#include <unordered_map>

#include "components/simple_scene.h"
#include "components/text_renderer.h"
#include "components/transform.h"
#include "lab_m1/Tema1/Editor.h"
#include "lab_m1/Tema1/Breakout.h"

class Mesh;

namespace m1
{
    class Tema1 : public gfxc::SimpleScene
    {
    public:
        Tema1();
        ~Tema1();

        void Init() override;
        void DrawText(const std::string& text, float x, float y, float size, const glm::vec3& color);
        glm::ivec2 GetResolution() const;
        glm::vec2 ScreenToUi(int mouseX, int mouseY) const;
        void Draw2D(Mesh* mesh, const glm::mat3& modelMatrix, const std::string& shaderName = "VertexColor");
    private:
        gfxc::TextRenderer* textRenderer = nullptr;
        int textFontSize = 48;
        enum class Mode { EDITOR, GAME };
        Mode mode = Mode::EDITOR;

        glm::vec2 baseRes = glm::vec2(1280.f, 720.f);
        float uiScale = 1.f;
        glm::vec2 uiOffset = glm::vec2(0.f);

        void RecomputeUiTransform(int width, int height);
        void Update(float deltaTimeSeconds) override;
        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;
        Editor editor;
        Breakout breakout;
    
    };
}
