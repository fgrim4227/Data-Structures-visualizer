/**
 * @file Command.hpp
 * @brief Command pattern hierarchy for time-based visual animations and deferred state mutations.
 */

#pragma once
#include <SFML/Graphics.hpp>
#include "VisualNode.hpp"
#include <cstdint>
#include <functional>

/**
 * @brief Abstract base for queued animation steps executed one at a time by DataStructure::step().
 */
class VisualCommand {
public:
    virtual ~VisualCommand() = default;

    /**
     * @brief Advances this command by @p dt seconds.
     * @return true when the command is complete and should be popped from the queue.
     */
    virtual bool execute(float dt) = 0; 
};

/**
 * @brief Temporarily tints a VisualNode with @p targetColor for @p duration seconds, then restores its prior color.
 */
class HighlightNodeCommand : public VisualCommand {
private:
    VisualNode* node;
    sf::Color targetColor;
    sf::Color originalColor;
    float duration;
    float elapsedTime;
    bool started = false;

public:
    HighlightNodeCommand(VisualNode* n, sf::Color color, float time) 
        : node(n), targetColor(color), duration(time), elapsedTime(0.0f) {}

    bool execute(float dt) override {
        if (!node) return true;
        // Capture the original color on first tick (not at construction) so sequential highlights compose cleanly.
        if (!started) {
            originalColor = node->getColor();
            started = true;
        } 

        elapsedTime += dt;
        if (elapsedTime >= duration) {
            node->setColor(originalColor);
            return true; 
        }

        node->setColor(targetColor);
        return false; 
    }
};

/**
 * @brief Smoothly interpolates a VisualNode's opacity from 0 (transparent) to 255 (opaque).
 */
class FadeInCommand : public VisualCommand {
private:
    VisualNode* node;
    float duration;
    float elapsedTime;
    bool started = false;

public:
    FadeInCommand(VisualNode* n, float time) 
        : node(n), duration(time), elapsedTime(0.0f) {}

    bool execute(float dt) override {
        if (!node) return true;
        if (!started) {
            node->setOpacity(0);
            started = true;
        }

        elapsedTime += dt;
        float progress = (duration > 0.f) ? (elapsedTime / duration) : 1.0f;
        
        if (progress >= 1.0f) {
            node->setOpacity(255);
            return true;
        }

        node->setOpacity(static_cast<std::uint8_t>(255 * progress));
        return false;
    }
};

/**
 * @brief Smoothly interpolates a VisualNode's opacity from 255 (opaque) to 0 (transparent).
 */
class FadeOutCommand : public VisualCommand {
private:
    VisualNode* node;
    float duration;
    float elapsedTime;
    bool started = false;

public:
    FadeOutCommand(VisualNode* n, float time) 
        : node(n), duration(time), elapsedTime(0.0f) {}

    bool execute(float dt) override {
        if (!node) return true;
        if (!started) {
            started = true;
        }

        elapsedTime += dt;
        float progress = (duration > 0.f) ? (elapsedTime / duration) : 1.0f;
        
        if (progress >= 1.0f) {
            node->setOpacity(0);
            return true;
        }

        node->setOpacity(static_cast<std::uint8_t>(255 * (1.0f - progress)));
        return false;
    }
};

/**
 * @brief Runs a one-shot callback on its first tick, then optionally waits @p waitTime seconds.
 *
 * Used to synchronize structural mutations (insert/delete/rotate/status updates) with the visual queue.
 */
class ActionCommand : public VisualCommand {
private:
    std::function<void()> action;
    float duration;
    float elapsedTime = 0.0f;
    bool started = false;

public:
    ActionCommand(std::function<void()> act, float waitTime = 0.0f)
        : action(std::move(act)), duration(waitTime) {}

    bool execute(float dt) override {
        if (!started) {
            started = true;
            if (action) action();
        }
        elapsedTime += dt;
        return elapsedTime >= duration;
    }
};

/**
 * @brief Runs a callback that returns whether a layout tween was triggered, waiting only if true.
 *
 * Allows multi-step animations (such as tree rotations or heap shifts) to skip unnecessary pauses
 * when no node actually moved.
 */
class TweenStepCommand : public VisualCommand {
private:
    std::function<bool()> stepAction;
    float waitDuration;
    float elapsedTime = 0.0f;
    bool started = false;
    bool needsWait = false;

public:
    TweenStepCommand(std::function<bool()> act, float duration = 0.5f)
        : stepAction(std::move(act)), waitDuration(duration) {}

    bool execute(float dt) override {
        if (!started) {
            started = true;
            if (stepAction) {
                needsWait = stepAction();
            }
            if (!needsWait) return true;
        }
        elapsedTime += dt;
        return elapsedTime >= waitDuration;
    }
};
