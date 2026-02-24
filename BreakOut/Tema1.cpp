#include "lab_m1/Tema1/Tema1.h"
#include "components/text_renderer.h"
#include "core/gpu/mesh.h"
#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "core/managers/resource_path.h"
#include "utils/text_utils.h"
#include <GLFW/glfw3.h>


using namespace std;
using namespace m1;

Tema1::Tema1() {}
Tema1::~Tema1() {}



void Tema1::DrawText(const std::string& text, float x, float y, float size, const glm::vec3& color)
{
    if (!textRenderer) return;

    auto res = window->GetResolution();
    float sx = uiOffset.x + x * uiScale;
    float sy_ui = uiOffset.y + y * uiScale;
    float sy_flip = (float)res.y - sy_ui;
    float scale = (size * uiScale) / (float)textFontSize;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    textRenderer->RenderText(text, sx, sy_flip, scale, color);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
}


void Tema1::RecomputeUiTransform(int width, int height)
{
    uiScale = std::min(width / baseRes.x, height / baseRes.y);
    uiOffset.x = (width - baseRes.x * uiScale) * 0.5f;
    uiOffset.y = (height - baseRes.y * uiScale) * 0.5f;
}

glm::ivec2 Tema1::GetResolution() const
{
    return window->GetResolution();
}

glm::vec2 Tema1::ScreenToUi(int mouseX, int mouseY) const
{
    auto res = window->GetResolution();
    float sx = (float)mouseX;
    float sy = (float)(res.y - mouseY);
    float ux = (sx - uiOffset.x) / uiScale;
    float uy = (sy - uiOffset.y) / uiScale;

    return glm::vec2(ux, uy);
}

void Tema1::Draw2D(Mesh* mesh, const glm::mat3& modelMatrix, const std::string& shaderName)
{
    glm::mat3 T(1.f);
    T[2][0] = uiOffset.x;
    T[2][1] = uiOffset.y;

    glm::mat3 S(1.f);
    S[0][0] = uiScale;
    S[1][1] = uiScale;

    glm::mat3 finalMatrix = (T * S) * modelMatrix;
    RenderMesh2D(mesh, shaders[shaderName], finalMatrix);
}

void Tema1::Init()
{
    auto res = window->GetResolution();
    RecomputeUiTransform(res.x, res.y);

    auto camera = GetSceneCamera();
    camera->SetOrthographic(0.f, (float)res.x, 0.f, (float)res.y, 0.01f, 400.f);
    camera->SetPosition(glm::vec3(0.f, 0.f, 50.f));
    camera->SetRotation(glm::vec3(0.f));
    camera->Update();
    GetCameraInput()->SetActive(false);

    if (textRenderer == nullptr) {
        textFontSize = 48;
        auto res = window->GetResolution();

        textRenderer = new gfxc::TextRenderer(window->props.selfDir, (GLuint)res.x, (GLuint)res.y);
        textRenderer->Load("assets/fonts/Hack-Bold.ttf", (GLuint)textFontSize);
        std::string fontPath1 = PATH_JOIN(window->props.selfDir, RESOURCE_PATH::FONTS, "Hack-Bold.ttf");

        if (textRenderer->Characters.empty()) {
            std::string fontPath2 = PATH_JOIN(window->props.selfDir, "assets/fonts/Hack-Bold.ttf");
            textRenderer->Load(fontPath2, (GLuint)textFontSize);
        }
    }
    editor.Init();
    breakout.Init();
}

void Tema1::Update(float deltaTimeSeconds)
{
    if (mode == Mode::EDITOR) {
        editor.Render(this);
        return;
    }
    else {
        breakout.Update(this, deltaTimeSeconds);
        breakout.Render(this);
    }
}

void Tema1::OnInputUpdate(float deltaTime, int mods)
{
    if (mode != Mode::GAME) return;

    bool leftHeld = window->KeyHold(GLFW_KEY_A) || window->KeyHold(GLFW_KEY_LEFT);
    bool rightHeld = window->KeyHold(GLFW_KEY_D) || window->KeyHold(GLFW_KEY_RIGHT);

    breakout.OnInputUpdate(deltaTime, leftHeld, rightHeld);
}

void Tema1::OnKeyPress(int key, int mods)
{
    if (mode != Mode::GAME) return;

    breakout.OnKeyPress(key);
}

void Tema1::OnKeyRelease(int key, int mods) {}

void Tema1::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (mode == Mode::EDITOR) {
        editor.OnMouseMove(this, mouseX, mouseY);
    }
}

void Tema1::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    if (mode == Mode::EDITOR) {
        editor.OnMouseBtnRelease(this, mouseX, mouseY, button);
    }
}

void Tema1::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    if (mode == Mode::EDITOR) {
        if (button == 1) {
            glm::vec2 pUi = ScreenToUi(mouseX, mouseY);

            if (editor.IsStartClicked(pUi) && editor.IsStartGreen()) {
                mode = Mode::GAME;
                breakout.SetShip(editor.GetShipCells(), editor.GetShipBounds());

                return;
            }
        }
        editor.OnMouseBtnPress(this, mouseX, mouseY, button);
        return;
    }

}


void Tema1::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}

void Tema1::OnWindowResize(int width, int height)
{
    glViewport(0, 0, width, height);

    auto camera = GetSceneCamera();
    camera->SetOrthographic(0.f, (float)width, 0.f, (float)height, 0.01f, 400.f);
    camera->Update();
    RecomputeUiTransform(width, height);

    if (textRenderer) {
        delete textRenderer;
        textRenderer = nullptr;
    }

    textRenderer = new gfxc::TextRenderer(window->props.selfDir, (GLuint)width, (GLuint)height);

    std::string fontPath1 = PATH_JOIN(window->props.selfDir, RESOURCE_PATH::FONTS, "Hack-Bold.ttf");
    textRenderer->Load(fontPath1, (GLuint)textFontSize);

    if (textRenderer->Characters.empty()) {
        std::string fontPath2 = PATH_JOIN(window->props.selfDir, "assets/fonts/Hack-Bold.ttf");
        textRenderer->Load(fontPath2, (GLuint)textFontSize);

        if (textRenderer->Characters.empty()) {
            std::string fontPath3 = "assets/fonts/Hack-Bold.ttf";
            textRenderer->Load(fontPath3, (GLuint)textFontSize);
        }
    }

}

