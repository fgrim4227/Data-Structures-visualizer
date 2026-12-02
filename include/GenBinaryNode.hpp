#pragma once
/**
 * @file GenBinaryNode.hpp
 * @brief Generic binary tree node combining logical links with an SFML VisualNode.
 */
#include "VisualNode.hpp"
#include "ValueUtils.hpp"

/**
 * @brief Node shared by pointer-based binary trees (BST and AVL).
 * @tparam T Stored value type.
 */
template <typename T>
struct BinaryNode {
    T data;
    int height = 1; // Cached subtree height (used by AVL for O(1) balance factor checks).
    BinaryNode* left = nullptr;
    BinaryNode* right = nullptr;
    VisualNode visual;

    /**
     * @brief Constructs a binary node and initializes its circular visual representation.
     * @param val Stored payload value.
     * @param font Font used to render the node label.
     * @param color Base fill color for the node circle.
     */
    BinaryNode(T val, const sf::Font& font, sf::Color color = sf::Color(46, 134, 222)) 
        : data(val), visual(formatValue(val), font, 35.f, color) {}
};
