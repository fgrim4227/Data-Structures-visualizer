#pragma once
#include <SFML/Graphics.hpp>
#include "VisualNode.hpp"
#include <cstdint>
#include <functional>

class VisualCommand {
public:
    virtual ~VisualCommand() = default;
    virtual bool execute(float dt) = 0; 
};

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
