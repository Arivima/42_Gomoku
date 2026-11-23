#pragma once

#include <SFML/Graphics/Color.hpp>
#include <cmath>
#include <cstdint>

// Every color of the interface, for the dark and light themes.
struct Palette {
    // Board
    sf::Color boardBackground;  // board surface + window clear color
    sf::Color boardLine;        // grid lines, star points
    sf::Color boardCoordinate;  // A-S / 1-19 labels

    // Stones (board, turn indicator, captures)
    sf::Color stoneBlack;
    sf::Color stoneWhite;
    sf::Color stoneBlackOutline;
    sf::Color stoneWhiteOutline;

    // Board marks. Shapes carry the meaning (dot, line, cross, ring, numbered disc);
    // colors only say neutral, good, bad or "endgame".
    sf::Color markLastMove;    // dot on the last stone (or its move number)
    sf::Color markWinLine;     // line through the winning alignment
    sf::Color markEndgame;     // line through a five that can still be broken, and the captures that break it
    sf::Color markCaptured;    // cross where the last move captured a stone
    sf::Color markForbidden;   // no-entry sign on a double-three, Pro opening zone
    sf::Color markThreat;      // ring around threatening stones, cross where a pair could be captured
    sf::Color markSuggestion;  // numbered disc: move suggested by the coach
    sf::Color markStudied;     // numbered disc: move the AI studied (debug)

    // Surfaces
    sf::Color surface;  // panel, bottom bar, popup box, start screen
    sf::Color border;   // separators, idle buttons

    // Text
    sf::Color text;
    sf::Color textSecondary;  // labels, hints, column headers
    sf::Color textOnAccent;   // text drawn on accent-colored surfaces and on the board marks

    // Accents
    sf::Color accent;          // selected button, turn banner, titles
    sf::Color accentActive;    // active toggle, legal move, start button
    sf::Color accentInactive;  // inactive toggle
    sf::Color accentDanger;    // illegal move, capture event, AI too slow

    sf::Color popupBackdrop;

    static Palette dark() {
        Palette p = common();
        p.boardBackground = sf::Color(238, 224, 196);
        p.boardLine = sf::Color(96, 84, 68);
        p.boardCoordinate = sf::Color(128, 114, 94);
        p.surface = sf::Color(31, 35, 43);
        p.border = sf::Color(58, 64, 76);
        p.text = sf::Color(232, 234, 238);
        p.textSecondary = sf::Color(140, 147, 160);
        p.accentActive = sf::Color(80, 180, 110);
        p.accentInactive = sf::Color(120, 126, 138);
        p.accentDanger = sf::Color(214, 80, 70);
        p.popupBackdrop = sf::Color(0, 0, 0, 150);
        return p;
    }

    static Palette light() {
        Palette p = common();
        p.boardBackground = sf::Color(245, 236, 214);
        p.boardLine = sf::Color(110, 96, 78);
        p.boardCoordinate = sf::Color(120, 106, 88);
        p.surface = sf::Color(244, 244, 247);
        p.border = sf::Color(205, 207, 214);
        p.text = sf::Color(30, 33, 40);
        p.textSecondary = sf::Color(110, 116, 128);
        p.accentActive = sf::Color(40, 150, 80);
        p.accentInactive = sf::Color(150, 154, 164);
        p.accentDanger = sf::Color(200, 50, 50);
        p.popupBackdrop = sf::Color(40, 40, 50, 110);
        return p;
    }

    // Easter eggs (hidden themes).

    // The dark theme with its surfaces cycling through the hues, one turn every 6 seconds.
    static Palette rainbow(float seconds) {
        const float hue = seconds * 60.f;
        Palette p = dark();
        p.boardBackground = hsv(hue, 0.35f, 0.95f);
        p.boardLine = hsv(hue + 180.f, 0.8f, 0.35f);
        p.boardCoordinate = p.boardLine;
        p.surface = hsv(hue + 180.f, 0.5f, 0.3f);
        p.border = hsv(hue + 90.f, 0.5f, 0.5f);
        p.accent = hsv(hue + 90.f, 0.7f, 0.8f);
        return p;
    }

    static Palette cats() {
        Palette p = dark();
        p.boardBackground = sf::Color(255, 182, 213);
        p.boardLine = sf::Color(219, 48, 130);
        p.boardCoordinate = sf::Color(180, 0, 100);
        p.surface = sf::Color(200, 70, 140);
        p.border = sf::Color(255, 150, 200);
        p.text = sf::Color::White;
        p.textSecondary = sf::Color(255, 220, 240);
        p.accent = sf::Color(150, 0, 90);
        return p;
    }

    static Palette dogs() {
        Palette p = dark();
        p.boardBackground = sf::Color(170, 150, 230);
        p.boardLine = sf::Color(40, 40, 120);
        p.boardCoordinate = sf::Color(40, 40, 120);
        p.surface = sf::Color(60, 40, 110);
        p.border = sf::Color(120, 100, 200);
        p.textSecondary = sf::Color(200, 190, 240);
        p.accent = sf::Color(100, 130, 255);
        return p;
    }

private:
    // Hue in degrees, saturation and value in [0, 1].
    static sf::Color hsv(float hue, float saturation, float value) {
        const float h = std::fmod(std::fmod(hue, 360.f) + 360.f, 360.f) / 60.f;
        const float c = value * saturation;
        const float x = c * (1.f - std::fabs(std::fmod(h, 2.f) - 1.f));
        const float rgb[6][3] = {{c, x, 0}, {x, c, 0}, {0, c, x}, {0, x, c}, {x, 0, c}, {c, 0, x}};
        const float* f = rgb[static_cast<int>(h) % 6];
        auto channel = [&](float v) { return static_cast<std::uint8_t>((v + value - c) * 255.f); };
        return {channel(f[0]), channel(f[1]), channel(f[2])};
    }

    // Colors shared by both themes.
    static Palette common() {
        Palette p;
        p.stoneBlack = sf::Color::Black;
        p.stoneWhite = sf::Color::White;
        p.stoneBlackOutline = sf::Color(120, 120, 120);
        p.stoneWhiteOutline = sf::Color::Black;
        p.markLastMove = sf::Color(24, 160, 144);
        p.markWinLine = sf::Color(36, 150, 138);
        p.markEndgame = sf::Color(160, 80, 215);
        p.markCaptured = sf::Color(205, 45, 45);
        p.markForbidden = sf::Color(205, 45, 45);
        p.markThreat = sf::Color(232, 134, 26);
        p.markSuggestion = sf::Color(46, 150, 72);
        p.markStudied = sf::Color(125, 131, 143);
        p.textOnAccent = sf::Color::White;
        p.accent = sf::Color(52, 128, 122);
        return p;
    }
};
