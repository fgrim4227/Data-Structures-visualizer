/**
 * @file DrawUtils.hpp
 * @brief Stateless SFML drawing helpers shared by all structure renderers.
 *
 * Provides the background grid, tree edges, arrows (single and double),
 * the "ground" symbol used to represent NULL pointers, text tags and
 * self-loops for graphs. All functions are header-only and take the target
 * window explicitly so they can be reused by any visualizer.
 */
#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <string>
#include <cstdint>

namespace DrawUtils {

/**
 * @brief Draws an infinite-looking grid covering the visible area of @p view.
 * @param spacing Distance in world units between grid lines.
 */
inline void drawBackgroundGrid(sf::RenderWindow& window, const sf::View& view, float spacing = 50.f) {
    sf::Vector2f center = view.getCenter();
    sf::Vector2f size = view.getSize();

    float left = center.x - size.x / 2.f;
    float right = center.x + size.x / 2.f;
    float top = center.y - size.y / 2.f;
    float bottom = center.y + size.y / 2.f;

    // Coarsen the grid when zoomed far out to avoid drawing too many lines.
    if (size.x / spacing > 120.f) spacing *= 2.f;
    if (size.x / spacing > 120.f) spacing *= 2.f;

    // Snap the first line to a multiple of spacing so the grid stays fixed in world space while panning.
    float startX = std::floor(left / spacing) * spacing;
    float startY = std::floor(top / spacing) * spacing;

    sf::Color gridColor(42, 46, 58, 120);
    sf::VertexArray lines(sf::PrimitiveType::Lines);

    for (float x = startX; x <= right; x += spacing) {
        lines.append(sf::Vertex(sf::Vector2f(x, top), gridColor));
        lines.append(sf::Vertex(sf::Vector2f(x, bottom), gridColor));
    }
    for (float y = startY; y <= bottom; y += spacing) {
        lines.append(sf::Vertex(sf::Vector2f(left, y), gridColor));
        lines.append(sf::Vertex(sf::Vector2f(right, y), gridColor));
    }
    window.draw(lines);
}

/**
 * @brief Draws a thick parent-to-child edge as a rotated rectangle.
 * @param alpha Opacity, used to fade edges in/out during animations.
 */
inline void drawTreeEdge(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, std::uint8_t alpha, float thickness = 2.5f) {
    if (alpha == 0) return;
    sf::Vector2f diff = to - from;
    float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
    if (len < 1.f) return;

    // sf::Lines has no thickness, so a rectangle rotated by atan2 is used instead.
    sf::RectangleShape line({len, thickness});
    line.setOrigin({0.f, thickness / 2.f});
    line.setPosition(from);
    line.setRotation(sf::radians(std::atan2(diff.y, diff.x)));
    line.setFillColor(sf::Color(180, 195, 220, alpha));
    window.draw(line);
}

/**
 * @brief Draws a colored thick edge between @p from and @p to, trimming optional node radii.
 */
inline void drawColoredEdge(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color color,
                            float thickness = 2.8f, float startOffset = 0.f, float endOffset = 0.f) {
    if (color.a == 0) return;
    sf::Vector2f diff = to - from;
    float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
    if (len <= startOffset + endOffset + 1.f) return;

    sf::Vector2f unit = diff / len;
    sf::Vector2f p1 = from + unit * startOffset;
    sf::Vector2f p2 = to - unit * endOffset;
    sf::Vector2f span = p2 - p1;
    float spanLen = std::sqrt(span.x * span.x + span.y * span.y);
    if (spanLen < 1.f) return;

    sf::RectangleShape line({spanLen, thickness});
    line.setOrigin({0.f, thickness / 2.f});
    line.setPosition(p1);
    line.setRotation(sf::radians(std::atan2(span.y, span.x)));
    line.setFillColor(color);
    window.draw(line);
}

/**
 * @brief Draws an arrow (shaft + triangular head) from @p from to @p to.
 * @param startOffset Distance trimmed at the start (e.g. source node radius).
 * @param endOffset   Distance trimmed at the end so the tip touches the target node border.
 * @param headSize    Length of the arrow head.
 */
inline void drawArrow(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color color, float startOffset = 0.f, float endOffset = 0.f, float headSize = 10.f) {
    if (color.a == 0) return;
    sf::Vector2f dir = to - from;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    // Skip when the nodes overlap: there is no room left for a visible arrow.
    if (len <= startOffset + endOffset + 2.f) return;

    sf::Vector2f unit = dir / len;
    sf::Vector2f p1 = from + unit * startOffset;
    sf::Vector2f p2 = to - unit * endOffset;

    // The shaft stops where the head begins so the two do not overlap.
    sf::Vector2f shaftEnd = p2 - unit * headSize;
    sf::Vector2f shaftVec = shaftEnd - p1;
    float shaftLen = std::sqrt(shaftVec.x * shaftVec.x + shaftVec.y * shaftVec.y);

    if (shaftLen > 0.5f) {
        sf::RectangleShape shaft({shaftLen, 2.5f});
        shaft.setOrigin({0.f, 1.25f});
        shaft.setPosition(p1);
        shaft.setRotation(sf::radians(std::atan2(unit.y, unit.x)));
        shaft.setFillColor(color);
        window.draw(shaft);
    }

    // Head triangle: tip at p2, base corners offset along the perpendicular vector.
    sf::Vector2f perp(-unit.y, unit.x);
    sf::ConvexShape head(3);
    head.setPoint(0, p2);
    head.setPoint(1, shaftEnd + perp * (headSize * 0.55f));
    head.setPoint(2, shaftEnd - perp * (headSize * 0.55f));
    head.setFillColor(color);
    window.draw(head);
}

/**
 * @brief Draws two parallel arrows in opposite directions (next/prev links).
 *
 * Used by doubly linked lists; each direction can be colored independently.
 * @param separation Perpendicular offset of each arrow from the center line.
 */
inline void drawDoubleArrow(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color forwardColor, sf::Color backwardColor, float nodeRadius = 35.f, float separation = 9.f) {
    sf::Vector2f dir = to - from;
    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < nodeRadius * 2.f + 4.f) return;

    sf::Vector2f unit = dir / len;
    sf::Vector2f perp(-unit.y, unit.x);

    drawArrow(window, from - perp * separation, to - perp * separation, forwardColor, nodeRadius, nodeRadius + 2.f, 9.f);
    drawArrow(window, to + perp * separation, from + perp * separation, backwardColor, nodeRadius, nodeRadius + 2.f, 9.f);
}

/**
 * @brief Draws an arrow ending in an electrical "ground" symbol labeled NULL.
 *
 * Visualizes a null pointer (e.g. the last node's next pointer).
 * @param groundTop Position of the top of the ground symbol.
 */
inline void drawGroundSymbol(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f groundTop, const sf::Font& font, std::uint8_t alpha, float startOffset = 35.f) {
    if (alpha == 0) return;
    sf::Color col(160, 175, 195, alpha);

    // Arrow from the node to the ground symbol.
    drawArrow(window, from, groundTop, col, startOffset, 2.f, 8.f);

    // Three decreasing horizontal bars: the classic electrical ground (GND / NULL) symbol.
    float widths[3] = {28.f, 18.f, 8.f};
    for (int i = 0; i < 3; ++i) {
        sf::RectangleShape bar({widths[i], 2.5f});
        bar.setOrigin({widths[i] / 2.f, 1.25f});
        bar.setPosition({groundTop.x, groundTop.y + 4.f + i * 6.f});
        bar.setFillColor(col);
        window.draw(bar);
    }

    sf::Text nullText(font, "NULL", 12);
    sf::FloatRect bounds = nullText.getLocalBounds();
    nullText.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
    nullText.setPosition({groundTop.x, groundTop.y + 28.f});
    nullText.setFillColor(sf::Color(150, 165, 185, alpha));
    window.draw(nullText);
}

/**
 * @brief Draws a centered text label inside a colored rounded-looking box.
 *
 * Used for pointer tags such as "head", "tail", "top" or "root".
 */
inline void drawTag(sf::RenderWindow& window, sf::Vector2f pos, const std::string& text, const sf::Font& font, sf::Color bgColor, std::uint8_t alpha = 255) {
    if (alpha == 0) return;
    sf::Text label(font, text, 13);
    sf::FloatRect bounds = label.getLocalBounds();
    sf::Vector2f pad(10.f, 6.f);
    sf::Vector2f rectSize(bounds.size.x + pad.x * 2.f, bounds.size.y + pad.y * 2.f);

    sf::RectangleShape bg(rectSize);
    bg.setOrigin({rectSize.x / 2.f, rectSize.y / 2.f});
    bg.setPosition(pos);
    bgColor.a = alpha;
    bg.setFillColor(bgColor);
    bg.setOutlineThickness(1.5f);
    bg.setOutlineColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(alpha * 0.8f)));
    window.draw(bg);

    // Text bounds have a non-zero position offset in SFML, so include it when centering.
    label.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
    label.setPosition(pos);
    label.setFillColor(sf::Color(255, 255, 255, alpha));
    window.draw(label);
}

/**
 * @brief Draws a circular loop above a node to represent a self-edge in a graph.
 * @param radius Radius of the node the loop is attached to.
 */
inline void drawSelfLoop(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color color) {
    if (color.a == 0) return;
    sf::CircleShape loop(radius * 0.65f);
    loop.setOrigin({radius * 0.65f, radius * 0.65f});
    loop.setPosition({center.x, center.y - radius * 1.15f});
    loop.setFillColor(sf::Color::Transparent);
    loop.setOutlineThickness(2.5f);
    loop.setOutlineColor(color);
    window.draw(loop);
}

} // namespace DrawUtils
