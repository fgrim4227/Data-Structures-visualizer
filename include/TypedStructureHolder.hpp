/**
 * @file TypedStructureHolder.hpp
 * @brief Polymorphic std::variant wrapper that hosts DS<int>, DS<double>, or DS<std::string>.
 *
 * Bridges string-based UI/file inputs with strongly typed templated data structures.
 * Automatically promotes the active instantiation along int -> double -> string
 * while migrating existing elements via exportValues()/insertImmediate(), and
 * compiles/applies custom ExprComparator expressions across type switches.
 */
#pragma once
#include <variant>
#include <string>
#include <vector>
#include <functional>
#include <cstdint>
#include "ValueUtils.hpp"
#include "ExprComparator.hpp"
#include "File_reader.hpp"

/**
 * @brief Holds one active instantiation of a templated structure DS<T> inside a std::variant.
 * @tparam DS Template-template parameter (e.g. BST, AVL, BinaryHeap, HashTable) taking one value type.
 */
template <template <typename> class DS>
class TypedStructureHolder {
private:
    const sf::Font& font;
    DataType activeType = DataType::Int;
    std::string compExpr = "a < b";
    sf::Color currentColor = sf::Color(46, 134, 222);
    std::variant<DS<int>, DS<double>, DS<std::string>> storage;

    /** @brief Compiles @c compExpr for the currently active variant alternative and installs it. */
    void applyStoredComparatorToActive() {
        std::string dummyStatus;
        bool dummyValid = false;
        std::visit([&](auto& ds) {
            using T = typename std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<T, DS<int>>) {
                ds.setComparator(ExprComp::compileComparator<int>(compExpr, dummyStatus, dummyValid));
            } else if constexpr (std::is_same_v<T, DS<double>>) {
                ds.setComparator(ExprComp::compileComparator<double>(compExpr, dummyStatus, dummyValid));
            } else {
                ds.setComparator(ExprComp::compileComparator<std::string>(compExpr, dummyStatus, dummyValid));
            }
        }, storage);
    }

public:
    /** @brief Initializes the holder with an empty DS<int> and the default "a < b" comparator. */
    explicit TypedStructureHolder(const sf::Font& f)
        : font(f), storage(std::in_place_index<0>, f) {
        currentColor = visit([](const auto& ds) { return ds.getNodeColor(); });
        applyStoredComparatorToActive();
    }

    DataType getType() const { return activeType; }
    const std::string& getCompExpr() const { return compExpr; }
    sf::Color getNodeColor() const { return currentColor; }

    /** @brief Updates the active structure's node color and persists it across type promotions. */
    void setNodeColor(sf::Color c) {
        currentColor = c;
        visit([c](auto& ds) { ds.setNodeColor(c); });
    }

    /** @brief Applies a generic callable @p fn to whichever DS<T> alternative is currently active. */
    template <typename Fn>
    decltype(auto) visit(Fn&& fn) {
        return std::visit(std::forward<Fn>(fn), storage);
    }

    /** @brief Const overload of visit(). */
    template <typename Fn>
    decltype(auto) visit(Fn&& fn) const {
        return std::visit(std::forward<Fn>(fn), storage);
    }

    /**
     * @brief Switches the active variant alternative to @p newType and migrates compatible values.
     *
     * Exports existing values as strings, emplaces the new DS<T>, re-applies the
     * stored comparator and node color, and re-inserts every value that parses into the target type.
     */
    void switchType(DataType newType) {
        if (newType == activeType) return;
        std::vector<std::string> snapshot = visit([](const auto& ds) { return ds.exportValues(); });
        bool wasManual = visit([](const auto& ds) { return ds.isManualStepMode(); });
        std::string extraCfg = visit([](const auto& ds) { return ds.serializeExtraConfig(); });

        activeType = newType;
        if (newType == DataType::Int) {
            storage.template emplace<0>(font);
        } else if (newType == DataType::Double) {
            storage.template emplace<1>(font);
        } else {
            storage.template emplace<2>(font);
        }

        visit([&](auto& ds) {
            ds.setManualStepMode(wasManual);
            ds.setNodeColor(currentColor);
            if (!extraCfg.empty()) ds.applyExtraConfig(extraCfg);
        });
        applyStoredComparatorToActive();

        // Re-insert previously stored elements without animation into the new instantiation.
        loadImmediateValues(snapshot);
    }

    /** @brief Inserts pre-validated string tokens synchronously without animation. */
    void loadImmediateValues(const std::vector<std::string>& vals) {
        visit([&](auto& ds) {
            using DSConcrete = std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<DSConcrete, DS<int>>) {
                for (const auto& s : vals) {
                    int v = 0;
                    if (parseValue<int>(s, v)) ds.insertImmediate(v);
                }
            } else if constexpr (std::is_same_v<DSConcrete, DS<double>>) {
                for (const auto& s : vals) {
                    double v = 0.0;
                    if (parseValue<double>(s, v)) ds.insertImmediate(v);
                }
            } else {
                for (const auto& s : vals) {
                    ds.insertImmediate(s);
                }
            }
        });
    }

    /** @brief Restores a saved comparator expression without clearing existing data (used by Slide Mode). */
    void setComparatorExprRaw(const std::string& expr) {
        compExpr = expr;
        applyStoredComparatorToActive();
    }

    /** @brief Promotes the active type (int -> double -> string) if needed to accommodate @p token. */
    void promoteForToken(const std::string& token) {
        DataType needed = promoteType(activeType, detectTokenType(token));
        if (needed != activeType) switchType(needed);
    }

    /** @brief Promotes the active type to at least @p incoming without downgrading. */
    void promoteForType(DataType incoming) {
        DataType needed = promoteType(activeType, incoming);
        if (needed != activeType) switchType(needed);
    }

    /**
     * @brief Validates and applies a new comparator expression, rebuilding the structure.
     *
     * Because a new ordering invalidates existing tree/heap invariants, all current
     * values are exported, the structure is cleared, the comparator is installed,
     * and the values are re-inserted via insertImmediate().
     * @return True if @p expr parsed and passed strict weak ordering validation.
     */
    bool applyComparator(const std::string& expr, std::string& outStatus, bool& outValid) {
        ExprComp::Parser parser;
        auto parsed = parser.parse(expr);
        outStatus = parsed.message;
        outValid = parsed.valid;
        if (!parsed.valid) return false;

        compExpr = expr;
        std::vector<std::string> snapshot = visit([](const auto& ds) { return ds.exportValues(); });

        visit([&](auto& ds) {
            ds.clear();
        });
        applyStoredComparatorToActive();
        loadImmediateValues(snapshot);
        return true;
    }

    /** @brief Auto-promotes the active type if needed, parses @p token, and enqueues an insertion. */
    bool insertToken(const std::string& token) {
        if (token.empty()) return false;
        promoteForToken(token);
        return visit([&](auto& ds) -> bool {
            using DSConcrete = std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<DSConcrete, DS<int>>) {
                int v = 0; if (parseValue<int>(token, v)) { ds.insert(v); return true; }
            } else if constexpr (std::is_same_v<DSConcrete, DS<double>>) {
                double v = 0.0; if (parseValue<double>(token, v)) { ds.insert(v); return true; }
            } else {
                ds.insert(token); return true;
            }
            return false;
        });
    }

    /** @brief Parses @p token into the active type (without promoting) and enqueues a removal. */
    bool removeToken(const std::string& token) {
        if (token.empty()) return false;
        return visit([&](auto& ds) -> bool {
            using DSConcrete = std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<DSConcrete, DS<int>>) {
                int v = 0; if (parseValue<int>(token, v)) { ds.remove(v); return true; }
            } else if constexpr (std::is_same_v<DSConcrete, DS<double>>) {
                double v = 0.0; if (parseValue<double>(token, v)) { ds.remove(v); return true; }
            } else {
                ds.remove(token); return true;
            }
            return false;
        });
    }

    /** @brief Parses @p token into the active type (without promoting) and enqueues a search. */
    bool searchToken(const std::string& token) {
        if (token.empty()) return false;
        return visit([&](auto& ds) -> bool {
            using DSConcrete = std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<DSConcrete, DS<int>>) {
                int v = 0; if (parseValue<int>(token, v)) { ds.search(v); return true; }
            } else if constexpr (std::is_same_v<DSConcrete, DS<double>>) {
                double v = 0.0; if (parseValue<double>(token, v)) { ds.search(v); return true; }
            } else {
                ds.search(token); return true;
            }
            return false;
        });
    }

    /** @brief Generates and enqueues @p count random values matching the active DataType. */
    void insertRandom(int count = 5) {
        visit([&](auto& ds) {
            using DSConcrete = std::decay_t<decltype(ds)>;
            if constexpr (std::is_same_v<DSConcrete, DS<int>>) {
                for (int i = 0; i < count; ++i) ds.insert(generateRandomValue<int>());
            } else if constexpr (std::is_same_v<DSConcrete, DS<double>>) {
                for (int i = 0; i < count; ++i) ds.insert(generateRandomValue<double>());
            } else {
                for (int i = 0; i < count; ++i) ds.insert(generateRandomValue<std::string>());
            }
        });
    }

    /** @brief Promotes once for the sequence's detected type and enqueues all loaded tokens. */
    void loadRawSequence(const RawSequenceResult& res) {
        if (!res.success) return;
        promoteForType(res.detectedType);
        for (const auto& tok : res.tokens) {
            insertToken(tok);
        }
    }

    void clear() { visit([](auto& ds) { ds.clear(); }); }
    void step(float dt) { visit([dt](auto& ds) { ds.step(dt); }); }
    void draw(sf::RenderWindow& window) { visit([&](auto& ds) { ds.draw(window); }); }
    std::string getStatus() const { return visit([](const auto& ds) -> std::string { return ds.getStatus(); }); }
    size_t getPendingOperationsCount() const { return visit([](const auto& ds) { return ds.getPendingOperationsCount(); }); }

    void setManualStepMode(bool manual) { visit([manual](auto& ds) { ds.setManualStepMode(manual); }); }
    bool advanceOneVisualStep(bool snapMotion = false) { return visit([snapMotion](auto& ds) { return ds.advanceOneVisualStep(snapMotion); }); }
    void finishAllAnimations() { visit([](auto& ds) { ds.finishAllAnimations(); }); }
    bool hasRemainingSteps() const { return visit([](const auto& ds) { return ds.hasRemainingSteps(); }); }
    void syncLayoutImmediate() { visit([](auto& ds) { ds.syncLayoutImmediate(); }); }
    void setDeterministicSeed(std::uint32_t seed) { visit([seed](auto& ds) { ds.setDeterministicSeed(seed); }); }
    std::vector<std::string> exportValues() const { return visit([](const auto& ds) { return ds.exportValues(); }); }
    std::string serializeExtraConfig() const { return visit([](const auto& ds) { return ds.serializeExtraConfig(); }); }
    void applyExtraConfig(const std::string& cfg) { visit([&cfg](auto& ds) { ds.applyExtraConfig(cfg); }); }
};
