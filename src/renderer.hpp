#pragma once

#include <windows.h>

namespace ink {

class Game;

class Renderer {
public:
    void render(HDC hdc, int width, int height, Game& game);
};

} // namespace ink
