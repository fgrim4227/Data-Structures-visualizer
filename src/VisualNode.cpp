/**
 * @file VisualNode.cpp
 * @brief Implementation of VisualNode rendering, opacity control, label centering, and tweened motion.
 */

#include <cmath>
#include <algorithm>
#include "VisualNode.hpp"

VisualNode::VisualNode(const std::string& value, const sf::Font& font, float radius, sf::Color color) 
    : shapeType(NodeShape::Circle),
      label(font, value, 18),
      subLabel(font, "", 12),
      baseColor(color)
{
    circleShape.setRadius(radius);
    circleShape.setPointCount(40);
    circleShape.setFillColor(color);
    circleShape.setOutlineThickness(2.5f);
    circleShape.setOutlineColor(sf::Color(235, 240, 250));
    circleShape.setOrigin({radius, radius});

    label.setFillColor(sf::Color::White);
    label.setOutlineColor(sf::Color(15, 18, 25));
    label.setOutlineThickness(1.f);

    subLabel.setFillColor(sf::Color(220, 230, 245));
    subLabel.setOutlineColor(sf::Color(15, 18, 25));
    subLabel.setOutlineThickness(1.f);

    centerLabels();
}

VisualNode::VisualNode(const std::string& value, const sf::Font& font, sf::Vector2f boxSize, sf::Color color)
    : shapeType(NodeShape::Box),
      label(font, value, 18),
      subLabel(font, "", 12),
      baseColor(color)
{
    rectShape.setSize(boxSize);
    rectShape.setFillColor(color);
    rectShape.setOutlineThickness(2.5f);
    rectShape.setOutlineColor(sf::Color(235, 240, 250));
    rectShape.setOrigin({boxSize.x / 2.0f, boxSize.y / 2.0f});

    label.setFillColor(sf::Color::White);
    label.setOutlineColor(sf::Color(15, 18, 25));
    label.setOutlineThickness(1.f);

    subLabel.setFillColor(sf::Color(190, 205, 225));
    subLabel.setOutlineColor(sf::Color(15, 18, 25));
    subLabel.setOutlineThickness(1.f);

    centerLabels();
}

void VisualNode::centerLabels() {
    sf::FloatRect textBounds = label.getLocalBounds();
    label.setOrigin({
        textBounds.position.x + textBounds.size.x / 2.0f,
        textBounds.position.y + textBounds.size.y / 2.0f
    });

    if (hasSubLabel) {
        sf::FloatRect subBounds = subLabel.getLocalBounds();
        subLabel.setOrigin({
            subBounds.position.x + subBounds.size.x / 2.0f,
            subBounds.position.y + subBounds.size.y / 2.0f
        });
        // Circles stack both labels inside the circle; boxes place the sub-label (e.g. index) below the box.
        if (shapeType == NodeShape::Circle) {
            label.setPosition({0.f, -8.f});
            subLabel.setPosition({0.f, 13.f});
        } else {
            label.setPosition({0.f, -4.f});
            subLabel.setPosition({0.f, rectShape.getSize().y / 2.0f + 14.f});
        }
    } else {
        label.setPosition({0.f, 0.f});
    }
}

void VisualNode::draw(sf::RenderTarget& target, sf::RenderStates states) const 
{
    states.transform *= getTransform();
    if (shapeType == NodeShape::Circle) {
        target.draw(circleShape, states);
    } else {
        target.draw(rectShape, states);
    }
    target.draw(label, states);
    if (hasSubLabel) {
        target.draw(subLabel, states);
    }
}

void VisualNode::setColor(sf::Color color) {
    // Preserve current alpha so color highlights do not clobber an active fade animation.
    std::uint8_t currentAlpha = getOpacity();
    color.a = currentAlpha;
    if (shapeType == NodeShape::Circle) {
        circleShape.setFillColor(color);
    } else {
        rectShape.setFillColor(color);
    }
}

sf::Color VisualNode::getColor() const {
    return (shapeType == NodeShape::Circle) ? circleShape.getFillColor() : rectShape.getFillColor();
}

void VisualNode::setBaseColor(sf::Color color) {
    baseColor = color;
    setColor(color);
}

sf::Color VisualNode::getBaseColor() const {
    return baseColor;
}

void VisualNode::setOutlineColor(sf::Color color) {
    color.a = getOpacity();
    if (shapeType == NodeShape::Circle) {
        circleShape.setOutlineColor(color);
    } else {
        rectShape.setOutlineColor(color);
    }
}

void VisualNode::setOpacity(std::uint8_t alpha) {
    if (shapeType == NodeShape::Circle) {
        sf::Color sc = circleShape.getFillColor();
        sc.a = alpha;
        circleShape.setFillColor(sc);

        sf::Color oc = circleShape.getOutlineColor();
        oc.a = alpha;
        circleShape.setOutlineColor(oc);
    } else {
        sf::Color sc = rectShape.getFillColor();
        sc.a = alpha;
        rectShape.setFillColor(sc);

        sf::Color oc = rectShape.getOutlineColor();
        oc.a = alpha;
        rectShape.setOutlineColor(oc);
    }
    
    sf::Color tc = label.getFillColor();
    tc.a = alpha;
    label.setFillColor(tc);
    sf::Color tco = label.getOutlineColor();
    tco.a = alpha;
    label.setOutlineColor(tco);

    sf::Color stc = subLabel.getFillColor();
    stc.a = alpha;
    subLabel.setFillColor(stc);
    sf::Color stco = subLabel.getOutlineColor();
    stco.a = alpha;
    subLabel.setOutlineColor(stco);
}

std::uint8_t VisualNode::getOpacity() const {
    return (shapeType == NodeShape::Circle) ? circleShape.getFillColor().a : rectShape.getFillColor().a;
}

void VisualNode::setString(const std::string& str) {
    label.setString(str);
    centerLabels();
}

void VisualNode::setSubString(const std::string& subStr) {
    subLabel.setString(subStr);
    hasSubLabel = !subStr.empty();
    centerLabels();
}

float VisualNode::getRadius() const {
    return (shapeType == NodeShape::Circle) ? circleShape.getRadius() : (rectShape.getSize().x / 2.0f);
}

sf::Vector2f VisualNode::getBoxSize() const {
    return (shapeType == NodeShape::Box) ? rectShape.getSize() : sf::Vector2f(circleShape.getRadius() * 2.f, circleShape.getRadius() * 2.f);
}

void VisualNode::setSpawnPosition(sf::Vector2f pos) {
    setPosition(pos);
    targetPosition = pos;
    positionInitialized = true;
}

void VisualNode::setTargetPosition(sf::Vector2f target) {
    targetPosition = target;
    // Snap on first placement so newly created nodes do not fly in from the origin (0, 0).
    if (!positionInitialized) {
        setPosition(target);
        positionInitialized = true;
    }
}

sf::Vector2f VisualNode::getTargetPosition() const {
    return targetPosition;
}

bool VisualNode::isMoving() const {
    if (!positionInitialized) return false;
    sf::Vector2f current = getPosition();
    sf::Vector2f diff = targetPosition - current;
    // Squared-distance threshold (> 1 px^2) gates queued operations until nodes settle.
    return (diff.x * diff.x + diff.y * diff.y) > 1.0f;
}

void VisualNode::update(float dt) {
    if (!positionInitialized) return;
    sf::Vector2f current = getPosition();
    sf::Vector2f diff = targetPosition - current;
    float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y);
    if (dist > 1.0f) {
        // Exponential ease-out (dist * 9) clamped to a 180 px/s floor so convergence finishes crisply.
        float speed = std::max(dist * 9.0f, 180.0f);
        float step = speed * dt;
        if (step >= dist) {
            setPosition(targetPosition);
        } else {
            move((diff / dist) * step);
        }
    } else {
        setPosition(targetPosition);
    }
}
