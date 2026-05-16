#include "ui/text_utils.hpp"

namespace TextUtils {

bool isEmoji(uint32_t cp) {
    return (cp >= 0x2300 && cp <= 0x27BF)       // Misc Technical → Dingbats
           || (cp >= 0x2B00 && cp <= 0x2BFF)    // Misc Symbols and Arrows
           || (cp >= 0x1F000 && cp <= 0x1FFFF)  // All supplementary emoji blocks
           || cp == 0x00A9 || cp == 0x00AE      // © ®
           || cp == 0x2122;                     // ™
}

void drawMixed(sf::RenderWindow& window, const sf::Font& mainFont, const sf::Font* emojiFont,
               const std::string& utf8Text, unsigned charSize, sf::Vector2f pos, sf::Color color) {
    if (utf8Text.empty()) return;

    sf::String sfStr = sf::String::fromUtf8(utf8Text.begin(), utf8Text.end());
    if (sfStr.isEmpty()) return;

    if (!emojiFont) {
        sf::Text t(mainFont, sfStr, charSize);
        t.setPosition(pos);
        t.setFillColor(color);
        window.draw(t);
        return;
    }

    float x = pos.x;
    sf::String segment;
    bool segIsEmoji = false;

    auto flush = [&]() {
        if (segment.isEmpty()) return;
        const sf::Font& font = segIsEmoji ? *emojiFont : mainFont;
        sf::Text t(font, segment, charSize);
        t.setPosition({x, pos.y});
        t.setFillColor(color);
        window.draw(t);
        // findCharacterPos(size) returns the position right after the last glyph
        x = t.findCharacterPos(segment.getSize()).x;
        segment.clear();
    };

    for (std::size_t i = 0; i < sfStr.getSize(); ++i) {
        const uint32_t cp = sfStr[i];
        const bool emoji = isEmoji(cp);
        if (!segment.isEmpty() && emoji != segIsEmoji) flush();
        segIsEmoji = emoji;
        segment += static_cast<char32_t>(cp);
    }
    flush();
}

}  // namespace TextUtils
