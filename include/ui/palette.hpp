#pragma once

#include <SFML/Graphics/Color.hpp>
#include <cmath>
#include <cstdint>

// Every color of the interface, for the dark and light themes.
struct Palette {
    // Board
    sf::Color boardBackground;  // wooden surface + window clear color
    sf::Color boardLine;        // grid lines, star points
    sf::Color boardCoordinate;  // A-S / 1-19 labels

    // Stones (board, turn indicator, captures)
    sf::Color stoneBlack;
    sf::Color stoneWhite;
    sf::Color stoneBlackOutline;
    sf::Color stoneWhiteOutline;

    // Ring overlays
    sf::Color ringLastMove;    // yellow — last placed stone
    sf::Color ringForbidden;   // red    — double-three
    sf::Color ringThreat;      // orange — threats
    sf::Color ringSuggestion;  // green  — coach suggestions
    sf::Color ringWinLine;     // blue   — winning alignment
    sf::Color captureMark;     // red ×  — stones captured by the last move
    sf::Color ringEndgame;     // violet — five that may still be broken, and the captures that break it

    // Debug candidates
    sf::Color candidateBadge;
    sf::Color candidateText;
    sf::Color heatLow;   // heat map: lowest score (blue)
    sf::Color heatHigh;  // heat map: highest score (red)

    // Surfaces
    sf::Color surface;           // panel, popup box, start screen
    sf::Color surfaceSecondary;  // bottom bar
    sf::Color border;            // separators, idle buttons

    // Text
    sf::Color text;
    sf::Color textSecondary;  // labels, hints, column headers
    sf::Color textOnAccent;   // text drawn on accent-colored buttons

    // Accents
    sf::Color accent;          // blue  — selected button, turn banner, underline
    sf::Color accentActive;    // green — active toggle, win, start button
    sf::Color accentInactive;  // gray  — inactive toggle
    sf::Color accentDanger;    // red   — illegal move, capture event
    sf::Color accentWarning;   // amber — endgame capture

    // Popups and warnings
    sf::Color popupBackdrop;
    sf::Color warningBackground;
    sf::Color warningText;

    static Palette dark() {
        Palette p = common();
        p.boardBackground = sf::Color(222, 184, 135);
        p.boardLine = sf::Color(0, 0, 0);
        p.boardCoordinate = sf::Color(90, 55, 20);
        p.ringLastMove = sf::Color(255, 215, 0);
        p.ringForbidden = sf::Color(220, 50, 50);
        p.ringThreat = sf::Color(255, 140, 0);
        p.ringSuggestion = sf::Color(50, 200, 50);
        p.ringWinLine = sf::Color(30, 144, 255);
        p.captureMark = sf::Color(200, 20, 20);
        p.ringEndgame = sf::Color(190, 60, 230);
        p.surface = sf::Color(40, 45, 55);
        p.surfaceSecondary = sf::Color(25, 28, 35);
        p.border = sf::Color(70, 75, 85);
        p.text = sf::Color(220, 220, 220);
        p.textSecondary = sf::Color(140, 140, 140);
        p.accentActive = sf::Color(75, 190, 90);
        p.accentInactive = sf::Color(160, 160, 160);
        p.accentDanger = sf::Color(200, 60, 60);
        p.accentWarning = sf::Color(200, 130, 0);
        p.popupBackdrop = sf::Color(0, 0, 0, 160);
        p.warningBackground = sf::Color(60, 40, 10);
        p.warningText = sf::Color(255, 180, 0);
        return p;
    }

    static Palette light() {
        Palette p = common();
        p.boardBackground = sf::Color(245, 222, 175);
        p.boardLine = sf::Color(80, 50, 20);
        p.boardCoordinate = sf::Color(60, 35, 10);
        p.ringLastMove = sf::Color(210, 165, 0);
        p.ringForbidden = sf::Color(210, 40, 40);
        p.ringThreat = sf::Color(215, 105, 0);
        p.ringSuggestion = sf::Color(30, 160, 50);
        p.ringWinLine = sf::Color(0, 110, 230);
        p.captureMark = sf::Color(190, 0, 0);
        p.ringEndgame = sf::Color(150, 30, 200);
        p.surface = sf::Color(245, 245, 250);
        p.surfaceSecondary = sf::Color(228, 228, 236);
        p.border = sf::Color(200, 200, 210);
        p.text = sf::Color(25, 25, 35);
        p.textSecondary = sf::Color(130, 130, 140);
        p.accentActive = sf::Color(40, 160, 58);
        p.accentInactive = sf::Color(160, 160, 170);
        p.accentDanger = sf::Color(200, 50, 50);
        p.accentWarning = sf::Color(190, 125, 0);
        p.popupBackdrop = sf::Color(40, 40, 50, 120);
        p.warningBackground = sf::Color(255, 248, 210);
        p.warningText = sf::Color(150, 90, 0);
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
        p.surfaceSecondary = hsv(hue + 180.f, 0.5f, 0.2f);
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
        p.surfaceSecondary = sf::Color(170, 30, 110);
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
        p.surfaceSecondary = sf::Color(45, 30, 90);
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
        p.candidateBadge = sf::Color(255, 195, 0, 220);
        p.candidateText = sf::Color::Black;
        p.heatLow = sf::Color(0, 20, 220, 75);
        p.heatHigh = sf::Color(220, 20, 0, 75);
        p.textOnAccent = sf::Color::White;
        p.accent = sf::Color(50, 100, 200);
        return p;
    }
};
