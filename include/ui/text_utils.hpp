#pragma once

#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>

namespace TextUtils {

// Returns true if the Unicode codepoint is in a standard emoji block.
bool isEmoji(uint32_t codepoint);

// Draws UTF-8 text, routing emoji codepoints to emojiFont and the rest to mainFont.
// Falls back to mainFont only when emojiFont is nullptr.
void drawMixed(sf::RenderWindow& window, const sf::Font& mainFont, const sf::Font* emojiFont,
               const std::string& utf8Text, unsigned charSize, sf::Vector2f pos, sf::Color color);

}  // namespace TextUtils
