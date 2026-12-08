
#include "GGEngine.hpp"

#include "assetloader/AssetLoader.hpp"
#include "fileio/fio.hpp"
#include "input/Mouse.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

constexpr int WINDOW_WIDTH = 1000;
constexpr int WINDOW_HEIGHT = 700;

const std::string SAVE_FILE = "cookieclicker.txt";

double cookies = 0.0;
double cookiesPerClick = 1.0;
double cookiesPerSecond = 0.0;

int clickUpgradeLevel = 0;
int bakerUpgradeLevel = 0;

assetloader::BufferedImage cookieImage;

// ------------------------------------------------------------
// Colors
// ------------------------------------------------------------

const UI::RGB BACKGROUND(38, 29, 42);
const UI::RGB PANEL(57, 43, 62);
const UI::RGB PANEL_LIGHT(75, 55, 80);
const UI::RGB TEXT_COLOR(255, 242, 220);
const UI::RGB MUTED(190, 170, 190);
const UI::RGB COOKIE_COLOR(190, 115, 55);
const UI::RGB BUTTON_COLOR(120, 75, 135);
const UI::RGB BUTTON_HOVER(155, 95, 170);
const UI::RGB GREEN(100, 190, 115);
const UI::RGB RED(220, 100, 100);

// ------------------------------------------------------------
// Small 5x7 bitmap font
// ------------------------------------------------------------

const std::uint8_t FONT[36][7] = {
    // A-Z
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31},

    // 0-9
    {14,17,19,21,25,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};

int fontIndex(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    return -1;
}

void drawText(
    UI::DrawComponent& draw,
    const std::string& text,
    float x,
    float y,
    int scale,
    const UI::RGB& color
) {
    float cursorX = x;

    for (char c : text) {
        if (c == ' ') {
            cursorX += 6 * scale;
            continue;
        }

        if (c == '.') {
            draw.DrawRect(
                Vector::Vec2D(cursorX + 2 * scale, y + 6 * scale),
                scale, scale, color
            );
            cursorX += 6 * scale;
            continue;
        }

        if (c == ':') {
            draw.DrawRect(
                Vector::Vec2D(cursorX + 2 * scale, y + 2 * scale),
                scale, scale, color
            );
            draw.DrawRect(
                Vector::Vec2D(cursorX + 2 * scale, y + 5 * scale),
                scale, scale, color
            );
            cursorX += 6 * scale;
            continue;
        }

        if (c == '+') {
            draw.DrawRect(
                Vector::Vec2D(cursorX + 2 * scale, y + scale),
                scale, 5 * scale, color
            );
            draw.DrawRect(
                Vector::Vec2D(cursorX, y + 3 * scale),
                5 * scale, scale, color
            );
            cursorX += 7 * scale;
            continue;
        }

        if (c == '-') {
            draw.DrawRect(
                Vector::Vec2D(cursorX, y + 3 * scale),
                5 * scale, scale, color
            );
            cursorX += 7 * scale;
            continue;
        }

        if (c == '%') {
            draw.DrawRect(
                Vector::Vec2D(cursorX, y),
                2 * scale, 2 * scale, color
            );
            draw.DrawRect(
                Vector::Vec2D(cursorX + 3 * scale, y + 5 * scale),
                2 * scale, 2 * scale, color
            );
            draw.DrawRect(
                Vector::Vec2D(cursorX + 2 * scale, y + 2 * scale),
                scale, 3 * scale, color
            );
            cursorX += 7 * scale;
            continue;
        }

        int index = fontIndex(c);

        if (index >= 0) {
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (FONT[index][row] & (1 << (4 - col))) {
                        draw.DrawRect(
                            Vector::Vec2D(
                                cursorX + col * scale,
                                y + row * scale
                            ),
                            static_cast<float>(scale),
                            static_cast<float>(scale),
                            color
                        );
                    }
                }
            }
        }

        cursorX += 6 * scale;
    }
}

// ------------------------------------------------------------
// Number formatting
// ------------------------------------------------------------

std::string formatNumber(double value) {
    std::ostringstream stream;

    if (value >= 1000000000.0) {
        stream << std::scientific << std::setprecision(2) << value;
    }
    else if (value >= 1000.0) {
        stream << std::fixed << std::setprecision(0) << value;
    }
    else if (value >= 100.0) {
        stream << std::fixed << std::setprecision(1) << value;
    }
    else {
        stream << std::fixed << std::setprecision(2) << value;
    }

    return stream.str();
}

// ------------------------------------------------------------
// Upgrade prices
// ------------------------------------------------------------

double clickUpgradeCost() {
    return 25.0 * std::pow(1.6, clickUpgradeLevel);
}

double bakerUpgradeCost() {
    return 50.0 * std::pow(1.5, bakerUpgradeLevel);
}

// ------------------------------------------------------------
// Save / Load
// ------------------------------------------------------------

bool saveGame() {
    fio::file file(SAVE_FILE);

    std::ostringstream data;

    data << "GGCOOKIE 1\n";
    data << std::setprecision(17);
    data << cookies << '\n';
    data << clickUpgradeLevel << '\n';
    data << bakerUpgradeLevel << '\n';

    if (!file.write(data.str())) {
        std::cerr << "Save failed: " << file.last_error() << '\n';
        return false;
    }

    std::cout << "Game saved!\n";
    return true;
}

bool loadGame() {
    fio::file file(SAVE_FILE);

    if (!file.exists) {
        std::cout << "No save found. Starting a new game.\n";
        return false;
    }

    std::string content = file.read();

    if (file.has_error()) {
        std::cerr << "Load failed: " << file.last_error() << '\n';
        return false;
    }

    std::istringstream data(content);

    std::string signature;
    int version = 0;

    double loadedCookies = 0.0;
    int loadedClickLevel = 0;
    int loadedBakerLevel = 0;

    if (!(data >> signature >> version
               >> loadedCookies
               >> loadedClickLevel
               >> loadedBakerLevel)) {
        std::cerr << "Invalid save file.\n";
        return false;
    }

    if (signature != "GGCOOKIE" || version != 1 ||
        !std::isfinite(loadedCookies) || loadedCookies < 0.0 ||
        loadedClickLevel < 0 || loadedClickLevel > 1000 ||
        loadedBakerLevel < 0 || loadedBakerLevel > 1000) {
        std::cerr << "Invalid save data.\n";
        return false;
    }

    cookies = loadedCookies;
    clickUpgradeLevel = loadedClickLevel;
    bakerUpgradeLevel = loadedBakerLevel;

    cookiesPerClick = 1.0 + clickUpgradeLevel;
    cookiesPerSecond = static_cast<double>(bakerUpgradeLevel);

    std::cout << "Save loaded!\n";
    return true;
}

// ------------------------------------------------------------
// UI helpers
// ------------------------------------------------------------

bool inside(
    float x,
    float y,
    float bx,
    float by,
    float width,
    float height
) {
    return x >= bx && x <= bx + width &&
           y >= by && y <= by + height;
}

void drawButton(
    UI::DrawComponent& draw,
    const std::string& label,
    float x,
    float y,
    float width,
    float height,
    bool hover,
    const UI::RGB& color = BUTTON_COLOR
) {
    draw.DrawRect(
        Vector::Vec2D(x, y),
        width,
        height,
        hover ? BUTTON_HOVER : color
    );

    drawText(
        draw,
        label,
        x + 12,
        y + (height - 14) / 2,
        2,
        TEXT_COLOR
    );
}

// ------------------------------------------------------------
// Cookie fallback drawing
// ------------------------------------------------------------

void drawFallbackCookie(UI::DrawComponent& draw) {
    draw.DrawRect(
        Vector::Vec2D(390, 240),
        220, 220,
        COOKIE_COLOR
    );

    draw.DrawRect(
        Vector::Vec2D(405, 225),
        190, 250,
        COOKIE_COLOR
    );

    const UI::RGB chip(75, 42, 30);

    draw.DrawRect(Vector::Vec2D(430, 280), 20, 20, chip);
    draw.DrawRect(Vector::Vec2D(530, 300), 20, 20, chip);
    draw.DrawRect(Vector::Vec2D(475, 390), 20, 20, chip);
    draw.DrawRect(Vector::Vec2D(550, 410), 20, 20, chip);
    draw.DrawRect(Vector::Vec2D(420, 400), 20, 20, chip);
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

}

int main() {
    UI::Window win("GGEngine - Cookie Clicker", WINDOW_WIDTH, WINDOW_HEIGHT);
    UI::DrawComponent draw(win);

    win.center();
    win.setResizable(false);
    win.setBackground(BACKGROUND);

    // Load the cookie image from beside the executable.
    cookieImage = assetloader::load_image("cookie.png");

    if (cookieImage.empty()) {
        std::cerr << "Could not load cookie.png: "
                  << assetloader::last_error() << '\n';
        std::cerr << "Using a temporary fallback cookie.\n";
    }

    loadGame();

    bool saveMessage = false;
    double saveMessageTimer = 0.0;

    win.run([&](float dt) {
        dt = std::max(0.0f, std::min(dt, 0.25f));

        // Automatic cookie production.
        cookies += cookiesPerSecond * dt;

        if (saveMessageTimer > 0.0) {
            saveMessageTimer -= dt;

            if (saveMessageTimer <= 0.0) {
                saveMessage = false;
            }
        }

        const float mouseX = Input::Mouse::getX();
        const float mouseY = Input::Mouse::getY();

        const bool cookieHover = inside(
            mouseX, mouseY, 350, 220, 300, 300
        );

        const bool saveHover = inside(
            mouseX, mouseY, 820, 30, 150, 55
        );

        const bool clickUpgradeHover = inside(
            mouseX, mouseY, 700, 170, 260, 100
        );

        const bool bakerUpgradeHover = inside(
            mouseX, mouseY, 700, 300, 260, 100
        );

        // Mouse interactions.
        if (Input::Mouse::isButtonPressed(Input::Mouse::Left)) {
            if (cookieHover) {
                cookies += cookiesPerClick;
            }
            else if (saveHover) {
                saveMessage = saveGame();
                saveMessageTimer = 2.0;
            }
            else if (clickUpgradeHover &&
                     cookies >= clickUpgradeCost()) {
                cookies -= clickUpgradeCost();
                ++clickUpgradeLevel;
                cookiesPerClick = 1.0 + clickUpgradeLevel;
            }
            else if (bakerUpgradeHover &&
                     cookies >= bakerUpgradeCost()) {
                cookies -= bakerUpgradeCost();
                ++bakerUpgradeLevel;
                cookiesPerSecond =
                    static_cast<double>(bakerUpgradeLevel);
            }
        }

        // ----------------------------------------------------
        // Draw screen
        // ----------------------------------------------------

        draw.ClearScreen(BACKGROUND);

        // Header
        draw.DrawRect(
            Vector::Vec2D(0, 0),
            WINDOW_WIDTH,
            100,
            PANEL
        );

        drawText(draw, "COOKIE CLICKER", 30, 30, 4, TEXT_COLOR);

        drawButton(
            draw, "SAVE",
            820, 30, 150, 55,
            saveHover,
            GREEN
        );

        // Cookie counter panel
        draw.DrawRect(
            Vector::Vec2D(30, 125),
            280, 120,
            PANEL
        );

        drawText(draw, "COOKIES", 50, 145, 2, MUTED);
        drawText(
            draw,
            formatNumber(std::floor(cookies)),
            50, 180, 3,
            TEXT_COLOR
        );

        drawText(
            draw,
            "PER CLICK: " + formatNumber(cookiesPerClick),
            35, 275, 1,
            TEXT_COLOR
        );

        drawText(
            draw,
            "PER SECOND: " + formatNumber(cookiesPerSecond),
            35, 300, 1,
            TEXT_COLOR
        );

        // Cookie
        drawText(draw, "CLICK THE COOKIE!", 375, 175, 2, TEXT_COLOR);

        if (!cookieImage.empty()) {
            draw.DrawImage(
                Vector::Vec2D(370, 220),
                cookieImage,
                260, 260
            );
        }
        else {
            drawFallbackCookie(draw);
        }

        if (cookieHover) {
            drawText(
                draw,
                "+" + formatNumber(cookiesPerClick) + " COOKIES",
                405, 510, 2,
                GREEN
            );
        }

        // Shop
        draw.DrawRect(
            Vector::Vec2D(680, 125),
            290, 420,
            PANEL
        );

        drawText(draw, "UPGRADES", 710, 140, 3, TEXT_COLOR);

        // Click upgrade
        drawButton(
            draw,
            "CLICK POWER",
            700, 180, 250, 55,
            clickUpgradeHover
        );

        drawText(
            draw,
            "COST: " + formatNumber(clickUpgradeCost()),
            710, 250, 1,
            cookies >= clickUpgradeCost() ? GREEN : RED
        );

        drawText(
            draw,
            "LEVEL: " + std::to_string(clickUpgradeLevel),
            710, 265, 1,
            MUTED
        );

        // Automatic production upgrade
        drawButton(
            draw,
            "AUTO BAKER",
            700, 320, 250, 55,
            bakerUpgradeHover
        );

        drawText(
            draw,
            "COST: " + formatNumber(bakerUpgradeCost()),
            710, 390, 1,
            cookies >= bakerUpgradeCost() ? GREEN : RED
        );

        drawText(
            draw,
            "LEVEL: " + std::to_string(bakerUpgradeLevel),
            710, 405, 1,
            MUTED
        );

        drawText(
            draw,
            "+1 COOKIE / SECOND",
            710, 445, 1,
            GREEN
        );

        // Save feedback
        if (saveMessage) {
            drawText(
                draw,
                "GAME SAVED!",
                410, 600, 2,
                GREEN
            );
        }

        drawText(
            draw,
            "PROGRESS IS SAVED WHEN YOU CLOSE THE GAME",
            170, 660, 1,
            MUTED
        );
    });

    // The game loop has ended, so save automatically.
    saveGame();

    return 0;
}
