#include "GGEngine.hpp"

int main() {
    UI::Window win("Hello, World!");
    UI::DrawComponent draw(win);

    win.center();
    win.setResizable(false);

    win.run([&](float dt){
        draw.ClearScreen();
        draw.DrawRect(Vector::Vec2D(0,0), 1280, 720, UI::RGB(0,0,255));
    });
}