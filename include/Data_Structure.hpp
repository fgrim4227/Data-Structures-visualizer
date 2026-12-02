/**
 * @file Data_Structure.hpp
 * @brief Abstract base class for animated data structures, owning the command/operation queues and comparator.
 */

#pragma once
#include <SFML/Graphics.hpp>
#include <queue>
#include <memory>
#include <functional>
#include <string>
#include <vector>
#include "Command.hpp"
#include "ValueUtils.hpp"

/**
 * @brief Common interface and animation-queue infrastructure for all visualized data structures.
 * @tparam T Element value type (int, double, or std::string).
 *
 * Uses a two-level queue: high-level user requests wait in operationQueue, and each operation
 * expands into fine-grained VisualCommand steps in commandQueue when the structure becomes idle.
 */
template <typename T>
class DataStructure {
protected:
    // Direct ownership of commandQueue here eliminates dangling-pointer / use-after-free risks
    // caused by member destruction order in States (commands hold raw VisualNode* pointers).
    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    std::queue<std::function<void()>> operationQueue;
    std::string statusMessage = "Listo";
    std::function<bool(const T&, const T&)> comp = [](const T& a, const T& b) { return a < b; };

    /** @brief Immediately updates the UI status banner text. */
    void setStatus(const std::string& msg) {
        statusMessage = msg;
    }

    /** @brief Schedules a status text update in sync with the visual command queue. */
    void enqueueStatus(const std::string& msg) {
        enqueueCommand(std::make_unique<ActionCommand>([this, msg]() {
            statusMessage = msg;
        }, 0.0f));
    }

    /** @brief Appends a visual animation or deferred action step to commandQueue. */
    void enqueueCommand(std::unique_ptr<VisualCommand> cmd) {
        commandQueue.push(std::move(cmd));
    }

    /** @brief Queues a high-level operation and dispatches it immediately if no commands are active. */
    void enqueueOperation(std::function<void()> op) {
        operationQueue.push(std::move(op));
        processNextOperationIfIdle();
    }

    /**
     * @brief Dispatches queued operations while commandQueue is empty.
     *
     * Derived classes typically call this from update(dt) only after all VisualNodes have finished
     * moving (i.e. !isMoving()), so layout tweens complete before the next operation begins.
     */
    void processNextOperationIfIdle() {
        while (commandQueue.empty() && !operationQueue.empty()) {
            auto op = std::move(operationQueue.front());
            operationQueue.pop();
            if (op) op();
        }
    }

    /** @brief Discards all pending visual commands and queued operations. */
    void clearQueues() {
        while (!commandQueue.empty()) commandQueue.pop();
        while (!operationQueue.empty()) operationQueue.pop();
    }

    // Ordering helpers derived from a single strict-weak-ordering comparator `comp`.
    bool isLess(const T& a, const T& b) const { return comp(a, b); }
    bool isGreater(const T& a, const T& b) const { return comp(b, a); }
    bool isEqual(const T& a, const T& b) const { return !comp(a, b) && !comp(b, a); }

public:
    virtual ~DataStructure() {
        clearQueues();
    }

    /** @brief Installs a custom strict-weak-ordering comparator (defaults to operator<). */
    void setComparator(std::function<bool(const T&, const T&)> c) {
        if (c) comp = std::move(c);
    }

    const std::string& getStatus() const { return statusMessage; }
    size_t getPendingOperationsCount() const { return operationQueue.size(); }
    bool isBusy() const { return !commandQueue.empty() || !operationQueue.empty(); }

    /**
     * @brief Advances the active visual command and then updates node tweens/layout by @p dt seconds.
     */
    void step(float dt) {
        if (dt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(dt)) {
                commandQueue.pop();
            }
        }
        update(dt);
    }

    /** @brief Inserts @p value with full step-by-step visualization. */
    virtual void insert(T value) = 0;

    /** @brief Inserts @p value without animation (used for bulk loads and type-promotion rebuilds). */
    virtual void insertImmediate(T value) { insert(value); }

    /** @brief Removes @p value with step-by-step visualization. */
    virtual void remove(T value) = 0;

    /** @brief Searches for @p value and highlights the traversal path. */
    virtual void search(T value) = 0;

    /** @brief Removes all elements and resets the structure's visual state. */
    virtual void clear() = 0;

    /** @brief Exports current elements as strings (used when rebuilding under a promoted DataType). */
    virtual std::vector<std::string> exportValues() const { return {}; }

    /** @brief Advances per-frame node tweens and drains operationQueue when idle. */
    virtual void update(float dt) = 0;

    /** @brief Draws edges, nodes, and auxiliary overlays into @p window. */
    virtual void draw(sf::RenderWindow& window) = 0;
};
