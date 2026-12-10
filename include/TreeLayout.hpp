/**
 * @file TreeLayout.hpp
 * @brief Contour-based Reingold-Tilford tidy tree layout shared across all tree visualizers.
 *
 * Computes overlap-free 2D positions where every node with two children is centered
 * halfway between them, single-child nodes offset left/right clearly by half a column
 * width, and neighboring subtrees are separated by at least @c hSpacing at every depth.
 */
#pragma once
#include <SFML/System/Vector2.hpp>
#include <vector>
#include <algorithm>
#include <utility>

namespace TreeLayout {

/**
 * @brief Computes Reingold-Tilford target positions for any binary tree structure.
 *
 * Works uniformly with raw node pointers, array indices (with -1 as null), or any
 * copyable handle type.
 *
 * @tparam NodeHandle Copyable node identifier (e.g. BinaryNode<T>*, TreapNode<T>*, or int).
 * @param root       Root node handle.
 * @param nullHandle Sentinel value representing an absent child (e.g. nullptr or -1).
 * @param getLeft    Callable returning the left child handle for a given node handle.
 * @param getRight   Callable returning the right child handle for a given node handle.
 * @param setPos     Callable receiving (NodeHandle, sf::Vector2f pos, int depth).
 * @param centerX    World X coordinate where the root node is anchored.
 * @param startY     World Y coordinate of the root level (depth 0).
 * @param hSpacing   Minimum horizontal separation between adjacent nodes at the same depth.
 * @param vSpacing   Vertical distance between consecutive tree levels.
 * @param outMinX    Optional output receiving the leftmost X coordinate assigned.
 * @param outMaxX    Optional output receiving the rightmost X coordinate assigned.
 */
template <typename NodeHandle, typename GetLeft, typename GetRight, typename SetPos>
inline void computeTidyLayout(NodeHandle root,
                              NodeHandle nullHandle,
                              GetLeft getLeft,
                              GetRight getRight,
                              SetPos setPos,
                              float centerX,
                              float startY,
                              float hSpacing,
                              float vSpacing,
                              float* outMinX = nullptr,
                              float* outMaxX = nullptr) {
    if (root == nullHandle) {
        if (outMinX) *outMinX = centerX;
        if (outMaxX) *outMaxX = centerX;
        return;
    }

    struct RTNode {
        NodeHandle handle;
        int leftIdx = -1;
        int rightIdx = -1;
        int depth = 0;
        float offsetL = 0.f;
        float offsetR = 0.f;
    };

    std::vector<RTNode> nodes;
    nodes.reserve(64);

    // Flatten the tree in pre-order so child relative offsets can be computed by integer index.
    auto buildFlat = [&](auto& self, NodeHandle h, int depth) -> int {
        if (h == nullHandle) return -1;
        int idx = static_cast<int>(nodes.size());
        nodes.push_back(RTNode{h, -1, -1, depth, 0.f, 0.f});
        int lIdx = self(self, getLeft(h), depth + 1);
        int rIdx = self(self, getRight(h), depth + 1);
        nodes[idx].leftIdx = lIdx;
        nodes[idx].rightIdx = rIdx;
        return idx;
    };

    int rootIdx = buildFlat(buildFlat, root, 0);
    if (rootIdx < 0) return;

    // Bottom-up pass: return (leftContour, rightContour) relative to node id at local x = 0.
    using Contours = std::pair<std::vector<float>, std::vector<float>>;
    auto layoutSubtree = [&](auto& self, int id) -> Contours {
        RTNode& n = nodes[id];
        if (n.leftIdx < 0 && n.rightIdx < 0) {
            return {{0.f}, {0.f}};
        }

        if (n.leftIdx >= 0 && n.rightIdx < 0) {
            auto [lL, lR] = self(self, n.leftIdx);
            n.offsetL = -0.5f * hSpacing;
            std::vector<float> leftC = {0.f};
            std::vector<float> rightC = {0.f};
            leftC.reserve(lL.size() + 1);
            rightC.reserve(lR.size() + 1);
            for (size_t d = 0; d < lL.size(); ++d) {
                leftC.push_back(lL[d] + n.offsetL);
                rightC.push_back(lR[d] + n.offsetL);
            }
            return {leftC, rightC};
        }

        if (n.leftIdx < 0 && n.rightIdx >= 0) {
            auto [rL, rR] = self(self, n.rightIdx);
            n.offsetR = 0.5f * hSpacing;
            std::vector<float> leftC = {0.f};
            std::vector<float> rightC = {0.f};
            leftC.reserve(rL.size() + 1);
            rightC.reserve(rR.size() + 1);
            for (size_t d = 0; d < rL.size(); ++d) {
                leftC.push_back(rL[d] + n.offsetR);
                rightC.push_back(rR[d] + n.offsetR);
            }
            return {leftC, rightC};
        }

        auto [lL, lR] = self(self, n.leftIdx);
        auto [rL, rR] = self(self, n.rightIdx);

        // Enforce at least hSpacing clearance between left subtree's right contour
        // and right subtree's left contour at every shared depth.
        float sep = hSpacing;
        size_t shared = std::min(lR.size(), rL.size());
        for (size_t d = 0; d < shared; ++d) {
            sep = std::max(sep, (lR[d] - rL[d]) + hSpacing);
        }

        // Center the parent strictly halfway above its two immediate children.
        n.offsetL = -sep * 0.5f;
        n.offsetR = sep * 0.5f;

        size_t maxD = std::max(lL.size(), rL.size());
        std::vector<float> leftC = {0.f};
        std::vector<float> rightC = {0.f};
        leftC.reserve(maxD + 1);
        rightC.reserve(maxD + 1);
        for (size_t d = 0; d < maxD; ++d) {
            bool hasL = (d < lL.size());
            bool hasR = (d < rL.size());
            if (hasL && hasR) {
                leftC.push_back(std::min(lL[d] + n.offsetL, rL[d] + n.offsetR));
                rightC.push_back(std::max(lR[d] + n.offsetL, rR[d] + n.offsetR));
            } else if (hasL) {
                leftC.push_back(lL[d] + n.offsetL);
                rightC.push_back(lR[d] + n.offsetL);
            } else {
                leftC.push_back(rL[d] + n.offsetR);
                rightC.push_back(rR[d] + n.offsetR);
            }
        }
        return {leftC, rightC};
    };

    layoutSubtree(layoutSubtree, rootIdx);

    float minX = centerX;
    float maxX = centerX;

    // Top-down pass: accumulate parent-to-child relative offsets from centerX.
    auto assignCoords = [&](auto& self, int id, float x, float y) -> void {
        if (id < 0) return;
        const RTNode& n = nodes[id];
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        setPos(n.handle, sf::Vector2f(x, y), n.depth);
        if (n.leftIdx >= 0) self(self, n.leftIdx, x + n.offsetL, y + vSpacing);
        if (n.rightIdx >= 0) self(self, n.rightIdx, x + n.offsetR, y + vSpacing);
    };

    assignCoords(assignCoords, rootIdx, centerX, startY);

    if (outMinX) *outMinX = minX;
    if (outMaxX) *outMaxX = maxX;
}

} // namespace TreeLayout
