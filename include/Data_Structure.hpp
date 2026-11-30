#pragma once
#include <SFML/Graphics.hpp>
#include <queue>
#include <memory>
#include <functional>
#include <string>
#include "Command.hpp"

template <typename T>
class DataStructure {
protected:
    std::queue<std::unique_ptr<VisualCommand>>* commandQueue = nullptr;
    std::queue<std::function<void()>> operationQueue;
    std::string statusMessage = "Listo";

    void setStatus(const std::string& msg) {
        statusMessage = msg;
    }

    void enqueueStatus(const std::string& msg) {
        enqueueCommand(std::make_unique<ActionCommand>([this, msg]() {
            statusMessage = msg;
        }, 0.0f));
    }

    void enqueueCommand(std::unique_ptr<VisualCommand> cmd) {
        if (commandQueue) commandQueue->push(std::move(cmd));
    }

    void enqueueOperation(std::function<void()> op) {
        operationQueue.push(std::move(op));
        processNextOperationIfIdle();
    }

    void processNextOperationIfIdle() {
        while ((!commandQueue || commandQueue->empty()) && !operationQueue.empty()) {
            auto op = std::move(operationQueue.front());
            operationQueue.pop();
            if (op) op();
        }
    }

    void clearQueues() {
        if (commandQueue) {
            while (!commandQueue->empty()) commandQueue->pop();
        }
        while (!operationQueue.empty()) operationQueue.pop();
    }

public:
    virtual ~DataStructure() = default;

    void setCommandQueue(std::queue<std::unique_ptr<VisualCommand>>* queue) {
        commandQueue = queue;
    }

    const std::string& getStatus() const { return statusMessage; }
    size_t getPendingOperationsCount() const { return operationQueue.size(); }

    virtual void insert(T value) = 0;
    virtual void remove(T value) = 0; 
    virtual void search(T value) = 0;
    virtual void clear() = 0;

    virtual void update(float dt) = 0; 
    virtual void draw(sf::RenderWindow& window) = 0;
};
