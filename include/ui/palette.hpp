#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>

struct Palette {
    // ── Board ─────────────────────────────────────────────────────────────────
    sf::Color boardBackground;  // wooden surface + window clear color
    sf::Color boardLine;        // grid lines, star points
    sf::Color boardCoordinate;  // A-T / 1-19 coordinate labels

    // ── Ring overlays ─────────────────────────────────────────────────────────
    sf::Color ringLastMove;    // yellow  — last placed stone
    sf::Color ringForbidden;   // red     — double-three violation
    sf::Color ringThreat;      // orange  — opponent threat cells
    sf::Color ringSuggestion;  // green   — coach move suggestions

    // ── Surfaces ──────────────────────────────────────────────────────────────
    sf::Color surface;           // panel, popup box, start screen background
    sf::Color surfaceSecondary;  // bottom bar (slightly darker/lighter)
    sf::Color border;            // separators, dividers, idle buttons

    // ── Text ──────────────────────────────────────────────────────────────────
    sf::Color text;           // primary text everywhere
    sf::Color textSecondary;  // secondary text — labels, hints, column headers

    // ── Accents ───────────────────────────────────────────────────────────────
    sf::Color accent;          // blue  — selected button, turn bg, underline
    sf::Color accentActive;    // green — active toggle, win, start button
    sf::Color accentInactive;  // gray  — inactive/disabled
    sf::Color accentDanger;    // red   — illegal move, capture event
    sf::Color accentWarning;   // amber — endgame capture

    // ── Popup overlay ─────────────────────────────────────────────────────────
    sf::Color popupBackdrop;  // semi-transparent backdrop behind popups

    // ── Warning box (panel endgame notice) ────────────────────────────────────
    sf::Color warningBackground;  // amber-tinted box fill
    sf::Color warningText;        // amber warning text

    // ─────────────────────────────────────────────────────────────────────────

    static Palette dark() {
        Palette p;
        p.boardBackground = sf::Color(222, 184, 135);
        p.boardLine = sf::Color(0, 0, 0);
        p.boardCoordinate = sf::Color(90, 55, 20);

        p.ringLastMove = sf::Color(255, 215, 0);
        p.ringForbidden = sf::Color(220, 50, 50);
        p.ringThreat = sf::Color(255, 140, 0);
        p.ringSuggestion = sf::Color(50, 200, 50);

        p.surface = sf::Color(40, 45, 55);
        p.surfaceSecondary = sf::Color(25, 28, 35);
        p.border = sf::Color(70, 75, 85);

        p.text = sf::Color(220, 220, 220);
        p.textSecondary = sf::Color(140, 140, 140);

        p.accent = sf::Color(50, 100, 200);
        p.accentActive = sf::Color(75, 190, 90);
        p.accentInactive = sf::Color(160, 160, 160);
        p.accentDanger = sf::Color(200, 60, 60);
        p.accentWarning = sf::Color(200, 130, 0);

        p.popupBackdrop = sf::Color(0, 0, 0, 160);

        p.warningBackground = sf::Color(60, 40, 10);
        p.warningText = sf::Color(255, 180, 0);
        return p;
    }

    // Returns an sf::Color from a hue in [0, 360), full saturation & value.
    static sf::Color hsvToRgb(float hue, uint8_t alpha = 255) {
        hue = std::fmod(hue, 360.f);
        if (hue < 0.f) hue += 360.f;
        float s = 1.f, v = 1.f;
        float c = v * s;
        float x = c * (1.f - std::fabs(std::fmod(hue / 60.f, 2.f) - 1.f));
        float m = v - c;
        float r, g, b;
        if (hue < 60.f) {
            r = c;
            g = x;
            b = 0;
        } else if (hue < 120.f) {
            r = x;
            g = c;
            b = 0;
        } else if (hue < 180.f) {
            r = 0;
            g = c;
            b = x;
        } else if (hue < 240.f) {
            r = 0;
            g = x;
            b = c;
        } else if (hue < 300.f) {
            r = x;
            g = 0;
            b = c;
        } else {
            r = c;
            g = 0;
            b = x;
        }
        return sf::Color(static_cast<uint8_t>((r + m) * 255), static_cast<uint8_t>((g + m) * 255),
                         static_cast<uint8_t>((b + m) * 255), alpha);
    }

    // Animated rainbow palette.  t = elapsed seconds (drives hue cycling).
    static Palette rainbow(float t) {
        // Speed: one full hue rotation every ~6 seconds
        float base = t * 60.f;

        auto hue = [&](float offset) -> sf::Color { return hsvToRgb(base + offset); };
        // Dimmed / pastel variant for backgrounds (reduced value)
        auto hueDim = [&](float offset) -> sf::Color {
            sf::Color c = hsvToRgb(base + offset);
            c.r = static_cast<uint8_t>(c.r * 0.55f + 100);
            c.g = static_cast<uint8_t>(c.g * 0.55f + 100);
            c.b = static_cast<uint8_t>(c.b * 0.55f + 100);
            return c;
        };

        Palette p;
        p.boardBackground = hueDim(0);
        p.boardLine = hue(180);
        p.boardCoordinate = hue(200);

        p.ringLastMove = hue(60);     // yellow-ish but cycling
        p.ringForbidden = hue(0);     // red-ish
        p.ringThreat = hue(30);       // orange-ish
        p.ringSuggestion = hue(120);  // green-ish

        p.surface = hueDim(30);
        p.surfaceSecondary = hueDim(50);
        p.border = hue(90);

        p.text = sf::Color(255, 255, 255);  // keep text readable
        p.textSecondary = sf::Color(220, 220, 220);

        p.accent = hue(240);
        p.accentActive = hue(120);
        p.accentInactive = sf::Color(160, 160, 160);
        p.accentDanger = hue(0);
        p.accentWarning = hue(40);

        p.popupBackdrop = sf::Color(0, 0, 0, 160);

        p.warningBackground = hueDim(45);
        p.warningText = hue(45);
        return p;
    }

    // Meow! Everything is pink. Cat mode activated.
    static Palette cat() {
        Palette p;
        p.boardBackground = sf::Color(255, 182, 213);  // hot pink board
        p.boardLine = sf::Color(219, 48, 130);         // deep pink lines
        p.boardCoordinate = sf::Color(180, 0, 100);    // magenta coords

        p.ringLastMove = sf::Color(255, 255, 100);    // yellow ring
        p.ringForbidden = sf::Color(255, 50, 150);    // pink-red forbidden
        p.ringThreat = sf::Color(255, 120, 200);      // pink threat
        p.ringSuggestion = sf::Color(200, 100, 255);  // purple suggestion

        p.surface = sf::Color(255, 105, 180);          // hot pink panel
        p.surfaceSecondary = sf::Color(255, 20, 147);  // deep pink bar
        p.border = sf::Color(255, 150, 200);           // light pink border

        p.text = sf::Color(255, 255, 255);           // white text
        p.textSecondary = sf::Color(255, 220, 240);  // pale pink secondary

        p.accent = sf::Color(220, 0, 120);            // pink accent
        p.accentActive = sf::Color(255, 0, 180);      // neon pink active
        p.accentInactive = sf::Color(255, 160, 210);  // pale pink inactive
        p.accentDanger = sf::Color(200, 0, 80);       // dark pink danger
        p.accentWarning = sf::Color(255, 80, 150);    // pink warning

        p.popupBackdrop = sf::Color(200, 0, 100, 140);  // pink overlay

        p.warningBackground = sf::Color(255, 180, 220);  // pale pink box
        p.warningText = sf::Color(150, 0, 80);           // deep pink text
        return p;
    }

    // Woof! Everything is violet and blue. Dog mode activated.
    static Palette dog() {
        Palette p;
        p.boardBackground = sf::Color(80, 50, 130);    // deep violet board
        p.boardLine = sf::Color(90, 120, 220);         // royal blue lines
        p.boardCoordinate = sf::Color(160, 140, 255);  // lavender coords

        p.ringLastMove = sf::Color(255, 230, 80);     // yellow ring
        p.ringForbidden = sf::Color(220, 60, 60);     // red forbidden
        p.ringThreat = sf::Color(100, 180, 255);      // sky blue threat
        p.ringSuggestion = sf::Color(200, 160, 255);  // violet suggestion

        p.surface = sf::Color(60, 40, 110);          // dark violet panel
        p.surfaceSecondary = sf::Color(45, 30, 90);  // deeper violet bar
        p.border = sf::Color(120, 100, 200);         // medium violet border

        p.text = sf::Color(255, 255, 255);           // white text
        p.textSecondary = sf::Color(200, 190, 240);  // lavender secondary

        p.accent = sf::Color(100, 130, 255);          // electric blue accent
        p.accentActive = sf::Color(160, 80, 255);     // vivid violet active
        p.accentInactive = sf::Color(130, 110, 180);  // muted violet inactive
        p.accentDanger = sf::Color(200, 50, 80);      // danger red
        p.accentWarning = sf::Color(180, 140, 255);   // violet warning

        p.popupBackdrop = sf::Color(40, 20, 80, 150);  // dark violet overlay

        p.warningBackground = sf::Color(100, 80, 160);  // violet box
        p.warningText = sf::Color(220, 210, 255);       // pale violet text
        return p;
    }

    static Palette light() {
        Palette p;
        p.boardBackground = sf::Color(245, 222, 175);
        p.boardLine = sf::Color(80, 50, 20);
        p.boardCoordinate = sf::Color(60, 35, 10);

        p.ringLastMove = sf::Color(210, 165, 0);
        p.ringForbidden = sf::Color(210, 40, 40);
        p.ringThreat = sf::Color(215, 105, 0);
        p.ringSuggestion = sf::Color(30, 160, 50);

        p.surface = sf::Color(245, 245, 250);
        p.surfaceSecondary = sf::Color(228, 228, 236);
        p.border = sf::Color(200, 200, 210);

        p.text = sf::Color(25, 25, 35);
        p.textSecondary = sf::Color(130, 130, 140);

        p.accent = sf::Color(50, 100, 200);
        p.accentActive = sf::Color(40, 160, 58);
        p.accentInactive = sf::Color(160, 160, 170);
        p.accentDanger = sf::Color(200, 50, 50);
        p.accentWarning = sf::Color(190, 125, 0);

        p.popupBackdrop = sf::Color(40, 40, 50, 120);

        p.warningBackground = sf::Color(255, 248, 210);
        p.warningText = sf::Color(150, 90, 0);
        return p;
    }
};
