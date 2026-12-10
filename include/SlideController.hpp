/**
 * @file SlideController.hpp
 * @brief Generic ghost-replay controller powering Presentation / Step-by-Step Slide Mode with Prev/Next.
 *
 * Records operations applied during a Slide Mode session relative to a captured base
 * snapshot. Whenever the user steps backward (`Prev`) or jumps to any step index,
 * a deterministic base state is restored and the exact recorded operations are
 * replayed silently up to the target step. Forward steps (`Next`) advance live with
 * full tween animations.
 */
#pragma once
#include "TypedStructureHolder.hpp"
#include <vector>
#include <functional>
#include <string>
#include <cstdint>
#include <algorithm>
#include <cstdlib>

/**
 * @brief Controls step-by-step slide navigation for any templated DataStructure<T>.
 * @tparam DS Template-template structure class hosted by TypedStructureHolder.
 */
template <template <typename> class DS>
class SlideController {
private:
    static constexpr int MAX_SIM_STEPS = 800;

    bool active = false;
    bool autoPlaying = false;
    float playTimer = 0.f;
    int currentStep = 0;
    int totalSteps = 0;
    std::uint32_t sessionSeed = 1337u;

    DataType baseType = DataType::Int;
    std::string baseCompExpr = "a < b";
    sf::Color baseColor = sf::Color(46, 134, 222);
    std::vector<std::string> baseValues;
    std::string baseExtraConfig;

    std::vector<std::function<void(TypedStructureHolder<DS>&)>> recordedOps;

    /** @brief Restores the captured base state cleanly into @p target in manual step mode. */
    void restoreBaseInto(TypedStructureHolder<DS>& target) const {
        target.clear();
        target.setManualStepMode(true);
        target.switchType(baseType);
        target.setComparatorExprRaw(baseCompExpr);
        target.setNodeColor(baseColor);

        // Treap's extra config already encodes exact (key, priority) topology;
        // other structures apply config (e.g. min/max heap, hash capacity/mode) before loading values.
        if (baseExtraConfig.rfind("TREAP:", 0) == 0) {
            target.applyExtraConfig(baseExtraConfig);
        } else {
            if (!baseExtraConfig.empty()) {
                target.applyExtraConfig(baseExtraConfig);
            }
            target.loadImmediateValues(baseValues);
        }
        target.setDeterministicSeed(sessionSeed);
        target.syncLayoutImmediate();
    }

    /** @brief Runs a ghost copy of all recorded operations to compute the exact total step count. */
    int simulateTotalSteps(const sf::Font& font) const {
        TypedStructureHolder<DS> ghost(font);
        restoreBaseInto(ghost);
        for (const auto& op : recordedOps) {
            op(ghost);
        }
        int steps = 0;
        while (steps < MAX_SIM_STEPS && ghost.advanceOneVisualStep(true)) {
            ++steps;
        }
        return steps;
    }

    /** @brief Rebuilds @p holder from the base snapshot and advances exactly @p target steps. */
    void rebuildToStep(TypedStructureHolder<DS>& holder, int target) {
        int clamped = std::clamp(target, 0, totalSteps);
        restoreBaseInto(holder);
        for (const auto& op : recordedOps) {
            op(holder);
        }
        for (int i = 0; i < clamped; ++i) {
            if (!holder.advanceOneVisualStep(true)) break;
        }
        holder.syncLayoutImmediate();
        currentStep = clamped;
    }

public:
    bool isActive() const { return active; }
    bool isAutoPlaying() const { return autoPlaying; }
    int getCurrentStep() const { return currentStep; }
    int getTotalSteps() const { return totalSteps; }

    void toggleAutoPlay() {
        if (!active) return;
        if (currentStep >= totalSteps) {
            autoPlaying = false;
            return;
        }
        autoPlaying = !autoPlaying;
        playTimer = 0.f;
    }

    /**
     * @brief Enters Slide Mode, settles active animations, and snapshots Step 0.
     */
    void enter(TypedStructureHolder<DS>& holder) {
        holder.finishAllAnimations();
        baseType = holder.getType();
        baseCompExpr = holder.getCompExpr();
        baseColor = holder.getNodeColor();
        baseValues = holder.exportValues();
        baseExtraConfig = holder.serializeExtraConfig();
        sessionSeed = static_cast<std::uint32_t>(std::rand()) + 101u;

        recordedOps.clear();
        currentStep = 0;
        totalSteps = 0;
        autoPlaying = false;
        playTimer = 0.f;
        active = true;

        holder.setManualStepMode(true);
        holder.setDeterministicSeed(sessionSeed);
    }

    /**
     * @brief Exits Slide Mode, completing any pending steps cleanly and resuming live playback.
     */
    void exit(TypedStructureHolder<DS>& holder) {
        if (!active) return;
        holder.finishAllAnimations();
        holder.setManualStepMode(false);
        recordedOps.clear();
        currentStep = 0;
        totalSteps = 0;
        autoPlaying = false;
        active = false;
    }

    /**
     * @brief Resets the Step 0 base snapshot to the current structure state (e.g. after Clear).
     */
    void resetBaseFromCurrent(TypedStructureHolder<DS>& holder) {
        holder.finishAllAnimations();
        baseType = holder.getType();
        baseCompExpr = holder.getCompExpr();
        baseColor = holder.getNodeColor();
        baseValues = holder.exportValues();
        baseExtraConfig = holder.serializeExtraConfig();
        sessionSeed = static_cast<std::uint32_t>(std::rand()) + 101u;
        recordedOps.clear();
        currentStep = 0;
        totalSteps = 0;
        autoPlaying = false;
        holder.setManualStepMode(true);
        holder.setDeterministicSeed(sessionSeed);
    }

    /**
     * @brief Keeps Slide Mode base color synchronized when changed from UI.
     */
    void updateBaseColor(sf::Color c) {
        baseColor = c;
    }

    /**
     * @brief Appends a new operation to the Slide Mode timeline and computes updated step count.
     */
    void recordAndRun(TypedStructureHolder<DS>& holder, const sf::Font& font,
                      std::function<void(TypedStructureHolder<DS>&)> op) {
        if (!active) {
            op(holder);
            return;
        }
        bool wasAtEnd = (currentStep == totalSteps);
        int prevTotal = totalSteps;
        recordedOps.push_back(op);
        totalSteps = simulateTotalSteps(font);
        autoPlaying = false;

        if (wasAtEnd) {
            op(holder);
            if (totalSteps > prevTotal && holder.advanceOneVisualStep(false)) {
                currentStep = prevTotal + 1;
            }
        } else {
            rebuildToStep(holder, currentStep);
        }
    }

    /** @brief Advances one visual step forward with smooth node tweening. */
    void nextStep(TypedStructureHolder<DS>& holder) {
        if (!active || currentStep >= totalSteps) {
            autoPlaying = false;
            return;
        }
        if (holder.advanceOneVisualStep(false)) {
            currentStep++;
        }
        if (currentStep >= totalSteps) {
            autoPlaying = false;
        }
    }

    /** @brief Steps backward one step by deterministically replaying recorded operations on the base snapshot. */
    void prevStep(TypedStructureHolder<DS>& holder) {
        if (!active || currentStep <= 0) return;
        autoPlaying = false;
        rebuildToStep(holder, currentStep - 1);
    }

    /** @brief Jumps directly to step index @p target in [0, totalSteps]. */
    void jumpToStep(TypedStructureHolder<DS>& holder, int target) {
        if (!active) return;
        autoPlaying = false;
        rebuildToStep(holder, target);
    }

    /** @brief Advances auto-play timer when Play is active inside Slide Mode. */
    void updateAutoPlay(float dt, float animSpeed, TypedStructureHolder<DS>& holder) {
        if (!active || !autoPlaying) return;
        playTimer += dt * std::max(0.25f, animSpeed);
        if (playTimer >= 0.72f) {
            playTimer = 0.f;
            nextStep(holder);
        }
    }
};
