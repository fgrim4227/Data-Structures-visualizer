/**
 * @file VisualNode.hpp
 * @brief Drawable circle/box node with opacity, optional sub-label, and tweened movement toward a target position.
 */

#ifndef VISUAL_NODE_HPP
#define VISUAL_NODE_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include <cstdint>

/** @brief Geometric silhouette rendered by a VisualNode. */
enum class NodeShape {
    Circle,
    Box
};

/**
 * @brief Shared visual primitive representing an element in trees, linked lists, arrays, stacks, and queues.
 *
 * Inherits sf::Drawable and sf::Transformable so positions can be animated smoothly toward
 * targetPosition via update(dt). Data structures query isMoving() to gate their operation
 * queues until layout transitions finish.
 */
class VisualNode : public sf::Drawable, public sf::Transformable 
{
    public:
        /** @brief Constructs a circular node (used for trees and linked lists). */
        VisualNode(const std::string& value, const sf::Font& font, float radius = 35.f, sf::Color color = sf::Color(46, 134, 222));

        /** @brief Constructs a rectangular node (used for arrays, stacks, queues, and memory cells). */
        VisualNode(const std::string& value, const sf::Font& font, sf::Vector2f boxSize, sf::Color color);

        /** @brief Renders the node shape, primary label, and optional sub-label. */
        void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    
        /** @brief Sets the current fill color while preserving the node's current opacity. */
        void setColor(sf::Color color);
        sf::Color getColor() const;

        /** @brief Updates the resting (unhighlighted) color and applies it immediately. */
        void setBaseColor(sf::Color color);
        sf::Color getBaseColor() const;

        /** @brief Sets the outline color while preserving the node's current opacity. */
        void setOutlineColor(sf::Color color);

        /** @brief Sets alpha for the shape, outline, and text labels (0 = invisible, 255 = opaque). */
        void setOpacity(std::uint8_t alpha);
        std::uint8_t getOpacity() const;

        /** @brief Sets the destination position that update(dt) tweens toward (snaps on first call). */
        void setTargetPosition(sf::Vector2f target);

        /** @brief Immediately places the node at @p pos and aligns targetPosition with it. */
        void setSpawnPosition(sf::Vector2f pos);
        sf::Vector2f getTargetPosition() const;

        /** @brief Returns true while the node is still more than 1 px away from targetPosition. */
        bool isMoving() const;

        /** @brief Advances smooth tweened movement toward targetPosition by @p dt seconds. */
        void update(float dt);

        /** @brief Updates the primary centered value label. */
        void setString(const std::string& str);

        /** @brief Sets or clears the secondary sub-label (e.g. balance factor, priority, or index). */
        void setSubString(const std::string& subStr);

        float getRadius() const;
        sf::Vector2f getBoxSize() const;
        NodeShape getShapeType() const { return shapeType; }
        
    private:
        /** @brief Recomputes local origins and offsets for label and subLabel after text changes. */
        void centerLabels();

        NodeShape shapeType = NodeShape::Circle;
        sf::CircleShape circleShape;
        sf::RectangleShape rectShape;
        sf::Text label;
        sf::Text subLabel;
        bool hasSubLabel = false;

        sf::Color baseColor;
        sf::Vector2f targetPosition{0.f, 0.f};
        bool positionInitialized = false;
};

#endif
