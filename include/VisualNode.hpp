#ifndef VISUAL_NODE_HPP
#define VISUAL_NODE_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include <cstdint>

enum class NodeShape {
    Circle,
    Box
};

class VisualNode : public sf::Drawable, public sf::Transformable 
{
    public:
        // Constructor para nodo circular (árboles, listas enlazadas)
        VisualNode(const std::string& value, const sf::Font& font, float radius = 35.f, sf::Color color = sf::Color(46, 134, 222));

        // Constructor para nodo rectangular (arreglos, pilas, colas, celdas de memoria)
        VisualNode(const std::string& value, const sf::Font& font, sf::Vector2f boxSize, sf::Color color);

        void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
    
        // Métodos para animaciones y propiedades visuales
        void setColor(sf::Color color);
        sf::Color getColor() const;
        void setBaseColor(sf::Color color);
        sf::Color getBaseColor() const;
        void setOutlineColor(sf::Color color);

        void setOpacity(std::uint8_t alpha); // 0 = invisible, 255 = opaco
        std::uint8_t getOpacity() const;

        void setTargetPosition(sf::Vector2f target);
        void setSpawnPosition(sf::Vector2f pos);
        sf::Vector2f getTargetPosition() const;
        bool isMoving() const;
        void update(float dt);

        void setString(const std::string& str);
        void setSubString(const std::string& subStr);

        float getRadius() const;
        sf::Vector2f getBoxSize() const;
        NodeShape getShapeType() const { return shapeType; }
        
    private:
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
