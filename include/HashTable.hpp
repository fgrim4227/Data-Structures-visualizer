/**
 * @file HashTable.hpp
 * @brief Visualized Hash Table supporting 5 collision-resolution modes and live rehashing.
 *
 * Modes supported:
 *  - ChainingList: Separate chaining using linked chains per bucket.
 *  - ChainingBST: Separate chaining using a Binary Search Tree per bucket (tidy layout).
 *  - LinearProbing: Open addressing with h(k, i) = (h1(k) + i) mod m and DEL tombstones.
 *  - QuadraticProbing: Open addressing with h(k, i) = (h1(k) + i^2) mod m.
 *  - DoubleHashing: Open addressing with h(k, i) = (h1(k) + i * h2(k)) mod m.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include "TreeLayout.hpp"
#include <vector>
#include <memory>
#include <string>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <queue>

/** @brief Collision-resolution strategy for HashTable. */
enum class HashMode {
    ChainingList = 0,
    ChainingBST = 1,
    LinearProbing = 2,
    QuadraticProbing = 3,
    DoubleHashing = 4
};

/**
 * @brief Animated Hash Table with open addressing (tombstones) and chaining (List / BST).
 * @tparam T Value/key type (int, double, or std::string) managed by DataStructure<T>.
 */
template <typename T>
class HashTable : public DataStructure<T> {
private:
    enum class SlotState { Empty, Occupied, Deleted };

    struct OpenSlot {
        SlotState state = SlotState::Empty;
        T data{};
        std::unique_ptr<VisualNode> visual;
    };

    struct ChainItem {
        T data{};
        std::unique_ptr<VisualNode> visual;
    };

    struct ListBucket {
        std::unique_ptr<VisualNode> header;
        std::vector<ChainItem> items;
    };

    struct BucketBSTNode {
        T data;
        BucketBSTNode* left = nullptr;
        BucketBSTNode* right = nullptr;
        VisualNode visual;

        BucketBSTNode(const T& val, const sf::Font& f, sf::Color col)
            : data(val), visual(formatValue(val), f, 23.f, col) {}
    };

    struct BSTBucket {
        std::unique_ptr<VisualNode> header;
        BucketBSTNode* root = nullptr;
    };

    static constexpr size_t MIN_CAPACITY = 7;
    static constexpr size_t MAX_CAPACITY = 53;

    const sf::Font& font;
    HashMode mode = HashMode::LinearProbing;
    size_t capacity = 11;
    size_t elementCount = 0;
    size_t collisionCount = 0;
    bool autoRehash = true;
    float growThreshold = 0.70f;
    float shrinkThreshold = 0.20f;
    bool suppressAutoRehash = false;
    std::string lastFormula = "h(k) = k mod 11";

    std::vector<OpenSlot> oaSlots;
    std::vector<ListBucket> listBuckets;
    std::vector<BSTBucket> bstBuckets;

    static const sf::Color EMPTY_SLOT_COLOR() { return sf::Color(38, 44, 58); }
    static const sf::Color TOMBSTONE_COLOR() { return sf::Color(115, 62, 42); }
    static const sf::Color BUCKET_HEADER_COLOR() { return sf::Color(52, 66, 92); }

    bool isOpenAddressing() const {
        return mode == HashMode::LinearProbing ||
               mode == HashMode::QuadraticProbing ||
               mode == HashMode::DoubleHashing;
    }

    static bool isPrime(size_t n) {
        if (n < 2) return false;
        if (n == 2 || n == 3) return true;
        if (n % 2 == 0 || n % 3 == 0) return false;
        for (size_t i = 5; i * i <= n; i += 6) {
            if (n % i == 0 || n % (i + 2) == 0) return false;
        }
        return true;
    }

    /** @brief Returns the smallest prime >= 2 * m (up to MAX_CAPACITY), mimicking vector doubling. */
    static size_t growPrimeCapacity(size_t m) {
        if (m >= MAX_CAPACITY) return MAX_CAPACITY;
        size_t candidate = std::max(MIN_CAPACITY, m * 2);
        while (candidate < MAX_CAPACITY && !isPrime(candidate)) {
            ++candidate;
        }
        if (candidate >= MAX_CAPACITY) return MAX_CAPACITY;
        return candidate;
    }

    /** @brief Returns the largest prime <= m / 2 (down to MIN_CAPACITY) for safe shrinking. */
    static size_t shrinkPrimeCapacity(size_t m) {
        if (m <= MIN_CAPACITY) return MIN_CAPACITY;
        size_t candidate = std::max(MIN_CAPACITY, m / 2);
        while (candidate > MIN_CAPACITY && !isPrime(candidate)) {
            --candidate;
        }
        return std::max(MIN_CAPACITY, candidate);
    }

    static size_t prevPrimeStep(size_t m) {
        if (m <= 7) return 5;
        size_t p = m - 1;
        while (p > 5 && !isPrime(p)) {
            --p;
        }
        return std::max<size_t>(5, p);
    }

    /** @brief Computes non-negative raw integer hash for int, double, or string keys. */
    size_t computeRawHash(const T& key) const {
        if constexpr (std::is_same_v<T, std::string>) {
            size_t h = 0;
            for (unsigned char c : key) {
                h = h * 31u + static_cast<size_t>(c);
            }
            return h;
        } else if constexpr (std::is_floating_point_v<T>) {
            long long scaled = std::llround(static_cast<double>(key) * 100.0);
            return static_cast<size_t>(scaled < 0 ? -scaled : scaled);
        } else {
            long long v = static_cast<long long>(key);
            return static_cast<size_t>(v < 0 ? -v : v);
        }
    }

    size_t h1(size_t raw) const { return raw % capacity; }

    size_t h2(size_t raw) const {
        size_t R = prevPrimeStep(capacity);
        return R - (raw % R);
    }

    size_t probeIndex(size_t raw, size_t attempt) const {
        size_t base = h1(raw);
        switch (mode) {
            case HashMode::LinearProbing:
                return (base + attempt) % capacity;
            case HashMode::QuadraticProbing:
                return (base + attempt * attempt) % capacity;
            case HashMode::DoubleHashing:
                return (base + attempt * h2(raw)) % capacity;
            default:
                return base;
        }
    }

    /** @brief Deallocates all nodes inside one bucket BST. */
    void delete_bucket_bst(BucketBSTNode* n) {
        if (!n) return;
        delete_bucket_bst(n->left);
        delete_bucket_bst(n->right);
        delete n;
    }

    void reset_storage() {
        for (auto& b : bstBuckets) {
            delete_bucket_bst(b.root);
            b.root = nullptr;
        }
        oaSlots.clear();
        listBuckets.clear();
        bstBuckets.clear();
        elementCount = 0;

        oaSlots.resize(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            oaSlots[i].state = SlotState::Empty;
            oaSlots[i].visual = std::make_unique<VisualNode>("-", font, sf::Vector2f(76.f, 56.f), EMPTY_SLOT_COLOR());
            oaSlots[i].visual->setSubString("[" + std::to_string(i) + "]");
        }

        listBuckets.resize(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            listBuckets[i].header = std::make_unique<VisualNode>("[" + std::to_string(i) + "]", font, sf::Vector2f(54.f, 40.f), BUCKET_HEADER_COLOR());
        }

        bstBuckets.resize(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            bstBuckets[i].header = std::make_unique<VisualNode>("[" + std::to_string(i) + "]", font, sf::Vector2f(56.f, 40.f), BUCKET_HEADER_COLOR());
        }
    }

    void mark_oa_slot_occupied(size_t idx, const T& val, bool flashHighlight = false) {
        oaSlots[idx].state = SlotState::Occupied;
        oaSlots[idx].data = val;
        oaSlots[idx].visual->setString(formatValue(val));
        oaSlots[idx].visual->setSubString("[" + std::to_string(idx) + "]");
        oaSlots[idx].visual->setBaseColor(this->nodeColor);
        if (flashHighlight) {
            oaSlots[idx].visual->setColor(sf::Color(46, 204, 113));
        }
    }

    void mark_oa_slot_deleted(size_t idx) {
        oaSlots[idx].state = SlotState::Deleted;
        oaSlots[idx].visual->setString("DEL");
        oaSlots[idx].visual->setSubString("[" + std::to_string(idx) + "] tumba");
        oaSlots[idx].visual->setBaseColor(TOMBSTONE_COLOR());
    }

    void mark_oa_slot_empty(size_t idx) {
        oaSlots[idx].state = SlotState::Empty;
        oaSlots[idx].visual->setString("-");
        oaSlots[idx].visual->setSubString("[" + std::to_string(idx) + "]");
        oaSlots[idx].visual->setBaseColor(EMPTY_SLOT_COLOR());
    }

    void bst_export_rec(BucketBSTNode* n, std::vector<std::string>& out) const {
        if (!n) return;
        bst_export_rec(n->left, out);
        out.push_back(formatValue(n->data));
        bst_export_rec(n->right, out);
    }

    void bst_insert_immediate_rec(BucketBSTNode*& n, const T& val, bool& inserted) {
        if (!n) {
            n = new BucketBSTNode(val, font, this->nodeColor);
            inserted = true;
            return;
        }
        if (this->isEqual(val, n->data)) { inserted = false; return; }
        if (this->isLess(val, n->data)) bst_insert_immediate_rec(n->left, val, inserted);
        else bst_insert_immediate_rec(n->right, val, inserted);
    }

    BucketBSTNode* bst_remove_immediate(BucketBSTNode* n, const T& key) {
        if (!n) return nullptr;
        if (this->isLess(key, n->data)) n->left = bst_remove_immediate(n->left, key);
        else if (this->isGreater(key, n->data)) n->right = bst_remove_immediate(n->right, key);
        else {
            if (!n->left || !n->right) {
                BucketBSTNode* tmp = n->left ? n->left : n->right;
                delete n;
                return tmp;
            }
            BucketBSTNode* succ = n->right;
            while (succ->left) succ = succ->left;
            n->data = succ->data;
            n->visual.setString(formatValue(n->data));
            n->right = bst_remove_immediate(n->right, succ->data);
        }
        return n;
    }

    /** @brief Collects all live typed values and rebuilds storage under the current mode/capacity. */
    void rebuild_with_existing(HashMode newMode, size_t newCap) {
        std::vector<std::string> vals = exportValues();
        mode = newMode;
        capacity = newCap;
        collisionCount = 0;
        reset_storage();
        suppressAutoRehash = true;
        for (const auto& tok : vals) {
            T parsed{};
            if (parseValue<T>(tok, parsed)) {
                insertImmediate(parsed);
            }
        }
        suppressAutoRehash = false;
    }

    /** @brief Builds a clear human-readable hash trace label for the canvas header. */
    std::string buildFormulaSummary(const T& key, size_t raw, size_t b0, size_t attempt = 0) const {
        std::string ks = formatValue(key);
        if (mode == HashMode::DoubleHashing) {
            size_t step = h2(raw);
            return "h1(" + ks + ")=" + std::to_string(b0) + ", h2=" + std::to_string(step) +
                   ", h=" + std::to_string(probeIndex(raw, attempt)) + " (i=" + std::to_string(attempt) + ")";
        }
        if (mode == HashMode::QuadraticProbing) {
            return "h(" + ks + ", i=" + std::to_string(attempt) + ") = (" + std::to_string(b0) +
                   " + " + std::to_string(attempt) + "^2) mod " + std::to_string(capacity) +
                   " = " + std::to_string(probeIndex(raw, attempt));
        }
        if (mode == HashMode::LinearProbing) {
            return "h(" + ks + ", i=" + std::to_string(attempt) + ") = (" + std::to_string(b0) +
                   " + " + std::to_string(attempt) + ") mod " + std::to_string(capacity) +
                   " = " + std::to_string(probeIndex(raw, attempt));
        }
        return "bucket(" + ks + ") = " + std::to_string(raw) + " mod " + std::to_string(capacity) + " = [" + std::to_string(b0) + "]";
    }

    // ---- Animated operations ----

    void perform_insert(T value) {
        std::string vStr = formatValue(value);
        size_t raw = computeRawHash(value);
        size_t base = h1(raw);
        lastFormula = buildFormulaSummary(value, raw, base, 0);
        this->enqueueStatus("Hash: " + lastFormula);

        if (isOpenAddressing()) {
            int firstTombstone = -1;
            for (size_t i = 0; i < capacity; ++i) {
                size_t idx = probeIndex(raw, i);
                if (oaSlots[idx].state == SlotState::Occupied) {
                    if (this->isEqual(oaSlots[idx].data, value)) {
                        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(241, 196, 15), 0.35f));
                        this->enqueueStatus("Clave " + vStr + " ya existe en [" + std::to_string(idx) + "].");
                        return;
                    }
                    // Collision! Highlight red and increment probe.
                    collisionCount++;
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(231, 76, 60), 0.28f));
                    lastFormula = buildFormulaSummary(value, raw, base, i + 1);
                    this->enqueueStatus("Colision en [" + std::to_string(idx) + "]! Siguiente sondeo: " + lastFormula);
                } else if (oaSlots[idx].state == SlotState::Deleted) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(243, 156, 18), 0.24f));
                    if (firstTombstone < 0) firstTombstone = static_cast<int>(idx);
                    if (mode == HashMode::LinearProbing || mode == HashMode::DoubleHashing) {
                        // In open addressing search must continue past Deleted until Empty,
                        // so scan remaining probes first to rule out duplicates before inserting at firstTombstone.
                    }
                } else {
                    size_t targetIdx = (firstTombstone >= 0) ? static_cast<size_t>(firstTombstone) : idx;
                    this->enqueueCommand(std::make_unique<TweenStepCommand>([this, targetIdx, value, vStr]() -> bool {
                        mark_oa_slot_occupied(targetIdx, value, false);
                        elementCount++;
                        this->setStatus("Insertado " + vStr + " en slot [" + std::to_string(targetIdx) + "].");
                        return false;
                    }, 0.05f));
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[targetIdx].visual.get(), sf::Color(46, 204, 113), 0.35f));
                    maybe_enqueue_auto_rehash();
                    return;
                }
            }

            if (firstTombstone >= 0) {
                size_t targetIdx = static_cast<size_t>(firstTombstone);
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, targetIdx, value, vStr]() -> bool {
                    mark_oa_slot_occupied(targetIdx, value, false);
                    elementCount++;
                    this->setStatus("Reutilizada tumba DEL [" + std::to_string(targetIdx) + "] para " + vStr + ".");
                    return false;
                }, 0.05f));
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[targetIdx].visual.get(), sf::Color(46, 204, 113), 0.35f));
                maybe_enqueue_auto_rehash();
                return;
            }

            this->enqueueStatus("Tabla llena / sondeo agotado para " + vStr + " (aplica Rehash).");
            if (autoRehash && capacity < MAX_CAPACITY) {
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                    size_t oldCap = capacity;
                    size_t newCap = growPrimeCapacity(capacity);
                    rebuild_with_existing(mode, newCap);
                    suppressAutoRehash = true;
                    insertImmediate(value);
                    suppressAutoRehash = false;
                    lastFormula = "Auto-Rehash (~2x): m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap);
                    this->setStatus("Auto-Rehash (tabla llena): duplicando m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap) + ".");
                    return true;
                }, 0.48f));
            }
            return;
        }

        if (mode == HashMode::ChainingList) {
            auto& bucket = listBuckets[base];
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(bucket.header.get(), sf::Color(241, 196, 15), 0.26f));
            if (!bucket.items.empty()) collisionCount++;

            for (auto& item : bucket.items) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(item.visual.get(), sf::Color(231, 76, 60), 0.22f));
                if (this->isEqual(item.data, value)) {
                    this->enqueueStatus("Clave " + vStr + " ya existe en cubeta [" + std::to_string(base) + "].");
                    return;
                }
            }

            ChainItem ci;
            ci.data = value;
            ci.visual = std::make_unique<VisualNode>(vStr, font, 22.f, this->nodeColor);
            ci.visual->setOpacity(0);
            VisualNode* ptr = ci.visual.get();
            bucket.items.push_back(std::move(ci));
            elementCount++;

            this->enqueueCommand(std::make_unique<FadeInCommand>(ptr, 0.35f));
            this->enqueueStatus("Insertado " + vStr + " en cubeta [" + std::to_string(base) + "] (Lista).");
            maybe_enqueue_auto_rehash();
            return;
        }

        // HashMode::ChainingBST
        auto& b = bstBuckets[base];
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(b.header.get(), sf::Color(241, 196, 15), 0.26f));
        if (b.root != nullptr) collisionCount++;

        BucketBSTNode** currPtr = &b.root;
        while (*currPtr) {
            BucketBSTNode* curr = *currPtr;
            if (this->isEqual(value, curr->data)) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.3f));
                this->enqueueStatus("Clave " + vStr + " ya existe en BST [" + std::to_string(base) + "].");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.24f));
            currPtr = this->isLess(value, curr->data) ? &curr->left : &curr->right;
        }

        auto* newNode = new BucketBSTNode(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        elementCount++;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.35f));
        this->enqueueStatus("Insertado " + vStr + " en cubeta [" + std::to_string(base) + "] (BST).");
        maybe_enqueue_auto_rehash();
    }

    void maybe_enqueue_auto_rehash() {
        if (!autoRehash) return;
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this]() -> bool {
            if (!autoRehash) return false;
            float lf = getLoadFactor();
            if (lf >= growThreshold && capacity < MAX_CAPACITY) {
                size_t oldCap = capacity;
                size_t newCap = growPrimeCapacity(capacity);
                if (newCap != oldCap) {
                    rebuild_with_existing(mode, newCap);
                    int pct = static_cast<int>(std::lround(growThreshold * 100.f));
                    lastFormula = "Auto-Rehash (~2x): m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap);
                    this->setStatus("Auto-Rehash (alpha >= " + std::to_string(pct) + "%): duplicando m " +
                                    std::to_string(oldCap) + " -> " + std::to_string(newCap) + ".");
                    return true;
                }
            }
            if (isOpenAddressing() && getEffectiveLoadFactor() >= growThreshold && getTombstoneCount() > 0) {
                size_t tombs = getTombstoneCount();
                rebuild_with_existing(mode, capacity);
                lastFormula = "Compactacion: " + std::to_string(tombs) + " tumbas DEL limpiadas";
                this->setStatus("Compactacion en m = " + std::to_string(capacity) + ": tumbas DEL purgadas.");
                return true;
            }
            return false;
        }, 0.50f));
    }

    void maybe_enqueue_auto_shrink() {
        if (!autoRehash) return;
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this]() -> bool {
            if (!autoRehash || capacity <= MIN_CAPACITY) return false;
            float effectiveShrink = std::min(shrinkThreshold, growThreshold * 0.45f);
            if (getLoadFactor() <= effectiveShrink) {
                size_t oldCap = capacity;
                size_t newCap = shrinkPrimeCapacity(capacity);
                if (newCap != oldCap) {
                    rebuild_with_existing(mode, newCap);
                    int pct = static_cast<int>(std::lround(effectiveShrink * 100.f));
                    lastFormula = "Auto-Shrink (~m/2): m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap);
                    this->setStatus("Auto-Shrink (alpha <= " + std::to_string(pct) + "%): reduciendo m " +
                                    std::to_string(oldCap) + " -> " + std::to_string(newCap) + ".");
                    return true;
                }
            }
            return false;
        }, 0.50f));
    }

    void perform_search(T value) {
        std::string vStr = formatValue(value);
        size_t raw = computeRawHash(value);
        size_t base = h1(raw);
        lastFormula = buildFormulaSummary(value, raw, base, 0);
        this->enqueueStatus("Buscando " + vStr + " | " + lastFormula);

        if (isOpenAddressing()) {
            for (size_t i = 0; i < capacity; ++i) {
                size_t idx = probeIndex(raw, i);
                if (oaSlots[idx].state == SlotState::Empty) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(26, 188, 156), 0.26f));
                    this->enqueueStatus("No encontrado " + vStr + " (slot vacio [" + std::to_string(idx) + "]).");
                    return;
                }
                if (oaSlots[idx].state == SlotState::Occupied && this->isEqual(oaSlots[idx].data, value)) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + vStr + " en slot [" + std::to_string(idx) + "] (sondeo #" + std::to_string(i + 1) + ")!");
                    return;
                }
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(26, 188, 156), 0.25f));
            }
            this->enqueueStatus("No encontrado " + vStr + ".");
            return;
        }

        if (mode == HashMode::ChainingList) {
            auto& bucket = listBuckets[base];
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(bucket.header.get(), sf::Color(26, 188, 156), 0.25f));
            for (auto& item : bucket.items) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(item.visual.get(), sf::Color(26, 188, 156), 0.24f));
                if (this->isEqual(item.data, value)) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(item.visual.get(), sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + vStr + " en cubeta [" + std::to_string(base) + "]!");
                    return;
                }
            }
            this->enqueueStatus("No encontrado " + vStr + " en cubeta [" + std::to_string(base) + "].");
            return;
        }

        auto& b = bstBuckets[base];
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(b.header.get(), sf::Color(26, 188, 156), 0.25f));
        BucketBSTNode* curr = b.root;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(26, 188, 156), 0.25f));
            if (this->isEqual(value, curr->data)) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " en BST [" + std::to_string(base) + "]!");
                return;
            }
            curr = this->isLess(value, curr->data) ? curr->left : curr->right;
        }
        this->enqueueStatus("No encontrado " + vStr + " en BST [" + std::to_string(base) + "].");
    }

    void perform_remove(T value) {
        std::string vStr = formatValue(value);
        size_t raw = computeRawHash(value);
        size_t base = h1(raw);
        lastFormula = buildFormulaSummary(value, raw, base, 0);
        this->enqueueStatus("Eliminando " + vStr + " | " + lastFormula);

        if (isOpenAddressing()) {
            for (size_t i = 0; i < capacity; ++i) {
                size_t idx = probeIndex(raw, i);
                if (oaSlots[idx].state == SlotState::Empty) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(243, 156, 18), 0.25f));
                    this->enqueueStatus("Valor " + vStr + " no encontrado.");
                    return;
                }
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(oaSlots[idx].visual.get(), sf::Color(243, 156, 18), 0.26f));
                if (oaSlots[idx].state == SlotState::Occupied && this->isEqual(oaSlots[idx].data, value)) {
                    this->enqueueCommand(std::make_unique<TweenStepCommand>([this, idx, vStr]() -> bool {
                        if (idx < oaSlots.size() && oaSlots[idx].state == SlotState::Occupied) {
                            mark_oa_slot_deleted(idx);
                            if (elementCount > 0) elementCount--;
                            this->setStatus("Eliminado " + vStr + " -> marcada tumba DEL en [" + std::to_string(idx) + "].");
                        }
                        return true;
                    }, 0.35f));
                    maybe_enqueue_auto_shrink();
                    return;
                }
            }
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
            return;
        }

        if (mode == HashMode::ChainingList) {
            auto& bucket = listBuckets[base];
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(bucket.header.get(), sf::Color(243, 156, 18), 0.25f));
            for (size_t i = 0; i < bucket.items.size(); ++i) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(bucket.items[i].visual.get(), sf::Color(243, 156, 18), 0.25f));
                if (this->isEqual(bucket.items[i].data, value)) {
                    this->enqueueCommand(std::make_unique<FadeOutCommand>(bucket.items[i].visual.get(), 0.25f));
                    this->enqueueCommand(std::make_unique<TweenStepCommand>([this, base, i, vStr]() -> bool {
                        if (base < listBuckets.size() && i < listBuckets[base].items.size()) {
                            listBuckets[base].items.erase(listBuckets[base].items.begin() + static_cast<long>(i));
                            if (elementCount > 0) elementCount--;
                            this->setStatus("Eliminado " + vStr + " de cubeta [" + std::to_string(base) + "].");
                        }
                        return true;
                    }, 0.35f));
                    maybe_enqueue_auto_shrink();
                    return;
                }
            }
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
            return;
        }

        auto& b = bstBuckets[base];
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(b.header.get(), sf::Color(243, 156, 18), 0.25f));
        BucketBSTNode* curr = b.root;
        bool found = false;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(243, 156, 18), 0.25f));
            if (this->isEqual(value, curr->data)) { found = true; break; }
            curr = this->isLess(value, curr->data) ? curr->left : curr->right;
        }
        if (!found) {
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
            return;
        }
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, base, value, vStr]() -> bool {
            if (base < bstBuckets.size()) {
                bstBuckets[base].root = bst_remove_immediate(bstBuckets[base].root, value);
                if (elementCount > 0) elementCount--;
                this->setStatus("Eliminado " + vStr + " de BST [" + std::to_string(base) + "].");
            }
            return true;
        }, 0.4f));
        maybe_enqueue_auto_shrink();
    }

    // ---- Layout & Drawing ----

    void update_positions() {
        if (isOpenAddressing()) {
            size_t cols = (capacity <= 11) ? capacity : 11;
            size_t rows = (capacity + cols - 1) / cols;
            float cellStepX = (capacity > 23) ? 84.f : 94.f;
            float cellStepY = (capacity > 23) ? 94.f : 112.f;
            float centerX = 780.f;
            float startY = (rows == 1) ? 330.f : (rows == 2 ? 270.f : (rows >= 4 ? 175.f : 220.f));

            for (size_t i = 0; i < oaSlots.size(); ++i) {
                size_t r = i / cols;
                size_t c = i % cols;
                size_t itemsInRow = (r + 1 < rows) ? cols : (capacity - r * cols);
                float rowW = static_cast<float>(itemsInRow - 1) * cellStepX;
                float x = centerX - rowW * 0.5f + static_cast<float>(c) * cellStepX;
                float y = startY + static_cast<float>(r) * cellStepY;
                if (oaSlots[i].visual) oaSlots[i].visual->setTargetPosition({x, y});
            }
            return;
        }

        if (mode == HashMode::ChainingList) {
            float startY = (capacity > 12) ? 105.f : 120.f;
            float rowStep = (capacity > 12) ? 48.f : 56.f;
            float headerX = 415.f;
            for (size_t b = 0; b < listBuckets.size(); ++b) {
                float y = startY + static_cast<float>(b) * rowStep;
                if (listBuckets[b].header) listBuckets[b].header->setTargetPosition({headerX, y});
                for (size_t k = 0; k < listBuckets[b].items.size(); ++k) {
                    if (listBuckets[b].items[k].visual) {
                        listBuckets[b].items[k].visual->setTargetPosition({headerX + 95.f + static_cast<float>(k) * 76.f, y});
                    }
                }
            }
            return;
        }

        // ChainingBST: give each bucket column enough width so neighboring BSTs never overlap.
        std::vector<float> colW(bstBuckets.size(), 86.f);
        float totalW = 0.f;
        for (size_t b = 0; b < bstBuckets.size(); ++b) {
            if (bstBuckets[b].root) {
                float minX = 0.f, maxX = 0.f;
                TreeLayout::computeTidyLayout<BucketBSTNode*>(
                    bstBuckets[b].root, nullptr,
                    [](BucketBSTNode* n) { return n->left; },
                    [](BucketBSTNode* n) { return n->right; },
                    [](BucketBSTNode*, sf::Vector2f, int) {},
                    0.f, 0.f, 54.f, 64.f, &minX, &maxX);
                colW[b] = std::max(86.f, (maxX - minX) + 58.f);
            }
            totalW += colW[b];
        }

        float curX = 780.f - totalW * 0.5f;
        float headerY = 155.f;
        for (size_t b = 0; b < bstBuckets.size(); ++b) {
            float colCenter = curX + colW[b] * 0.5f;
            curX += colW[b];
            if (bstBuckets[b].header) bstBuckets[b].header->setTargetPosition({colCenter, headerY});
            if (bstBuckets[b].root) {
                TreeLayout::computeTidyLayout<BucketBSTNode*>(
                    bstBuckets[b].root, nullptr,
                    [](BucketBSTNode* n) { return n->left; },
                    [](BucketBSTNode* n) { return n->right; },
                    [](BucketBSTNode* n, sf::Vector2f pos, int /*depth*/) {
                        n->visual.setTargetPosition(pos);
                    },
                    colCenter, headerY + 86.f, 54.f, 64.f);
            }
        }
    }

    void update_bst_anims(BucketBSTNode* n, float dt) {
        if (!n) return;
        n->visual.update(dt);
        update_bst_anims(n->left, dt);
        update_bst_anims(n->right, dt);
    }

    bool is_bst_moving(BucketBSTNode* n) const {
        if (!n) return false;
        if (n->visual.isMoving()) return true;
        return is_bst_moving(n->left) || is_bst_moving(n->right);
    }

    void draw_bst_bucket(sf::RenderWindow& window, BucketBSTNode* n) {
        if (!n) return;
        if (n->left && n->left->visual.getOpacity() > 0) {
            DrawUtils::drawTreeEdge(window, n->visual.getPosition(), n->left->visual.getPosition(), n->left->visual.getOpacity(), 2.f);
        }
        if (n->right && n->right->visual.getOpacity() > 0) {
            DrawUtils::drawTreeEdge(window, n->visual.getPosition(), n->right->visual.getPosition(), n->right->visual.getOpacity(), 2.f);
        }
        draw_bst_bucket(window, n->left);
        draw_bst_bucket(window, n->right);
        if (n->visual.getOpacity() > 0) window.draw(n->visual);
    }

    void apply_bst_color(BucketBSTNode* n, sf::Color c) {
        if (!n) return;
        n->visual.setBaseColor(c);
        apply_bst_color(n->left, c);
        apply_bst_color(n->right, c);
    }

    bool is_moving() const {
        if (isOpenAddressing()) {
            for (const auto& s : oaSlots) {
                if (s.visual && s.visual->isMoving()) return true;
            }
            return false;
        }
        if (mode == HashMode::ChainingList) {
            for (const auto& b : listBuckets) {
                if (b.header && b.header->isMoving()) return true;
                for (const auto& item : b.items) {
                    if (item.visual && item.visual->isMoving()) return true;
                }
            }
            return false;
        }
        for (const auto& b : bstBuckets) {
            if (b.header && b.header->isMoving()) return true;
            if (is_bst_moving(b.root)) return true;
        }
        return false;
    }

protected:
    void applyNodeColor(sf::Color c) override {
        for (auto& s : oaSlots) {
            if (s.state == SlotState::Occupied && s.visual) s.visual->setBaseColor(c);
        }
        for (auto& b : listBuckets) {
            for (auto& item : b.items) {
                if (item.visual) item.visual->setBaseColor(c);
            }
        }
        for (auto& b : bstBuckets) {
            apply_bst_color(b.root, c);
        }
    }

public:
    explicit HashTable(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(56, 142, 218);
        reset_storage();
    }

    ~HashTable() override {
        this->clearQueues();
        for (auto& b : bstBuckets) {
            delete_bucket_bst(b.root);
            b.root = nullptr;
        }
    }

    HashMode getMode() const { return mode; }
    size_t getCapacity() const { return capacity; }
    size_t getSize() const { return elementCount; }
    size_t getCollisions() const { return collisionCount; }
    float getLoadFactor() const { return capacity > 0 ? static_cast<float>(elementCount) / static_cast<float>(capacity) : 0.f; }
    bool& getAutoRehashRef() { return autoRehash; }
    float& getGrowThresholdRef() { return growThreshold; }
    float& getShrinkThresholdRef() { return shrinkThreshold; }
    bool isOpenAddressingMode() const { return isOpenAddressing(); }

    size_t getTombstoneCount() const {
        if (!isOpenAddressing()) return 0;
        size_t tombs = 0;
        for (const auto& s : oaSlots) {
            if (s.state == SlotState::Deleted) ++tombs;
        }
        return tombs;
    }

    float getEffectiveLoadFactor() const {
        if (capacity == 0) return 0.f;
        if (!isOpenAddressing()) return getLoadFactor();
        return static_cast<float>(elementCount + getTombstoneCount()) / static_cast<float>(capacity);
    }

    static const char* modeDisplayName(HashMode m) {
        switch (m) {
            case HashMode::ChainingList:     return "Cubetas: Listas Enlazadas";
            case HashMode::ChainingBST:      return "Cubetas: Arboles BST";
            case HashMode::LinearProbing:    return "Sondeo Lineal";
            case HashMode::QuadraticProbing: return "Sondeo Cuadratico";
            case HashMode::DoubleHashing:    return "Doble Hashing";
        }
        return "Sondeo Lineal";
    }

    void syncLayoutImmediate() override {
        update_positions();
        for (auto& s : oaSlots) { if (s.visual) s.visual->update(10.f); }
        for (auto& b : listBuckets) {
            if (b.header) b.header->update(10.f);
            for (auto& item : b.items) { if (item.visual) item.visual->update(10.f); }
        }
        for (auto& b : bstBuckets) {
            if (b.header) b.header->update(10.f);
            update_bst_anims(b.root, 10.f);
        }
    }

    std::string serializeExtraConfig() const override {
        int growPct = static_cast<int>(std::lround(growThreshold * 100.f));
        int shrinkPct = static_cast<int>(std::lround(shrinkThreshold * 100.f));
        return std::to_string(static_cast<int>(mode)) + "|" +
               std::to_string(capacity) + "|" +
               (autoRehash ? "1" : "0") + "|" +
               std::to_string(growPct) + "|" +
               std::to_string(shrinkPct);
    }

    void applyExtraConfig(const std::string& cfg) override {
        std::vector<std::string> parts;
        std::stringstream ss(cfg);
        std::string item;
        while (std::getline(ss, item, '|')) parts.push_back(item);
        if (parts.size() < 3) return;
        int mInt = std::atoi(parts[0].c_str());
        int capInt = std::atoi(parts[1].c_str());
        autoRehash = (parts[2] == "1");
        if (parts.size() >= 5) {
            int gPct = std::atoi(parts[3].c_str());
            int sPct = std::atoi(parts[4].c_str());
            growThreshold = std::clamp(static_cast<float>(gPct) / 100.f, 0.50f, 0.90f);
            shrinkThreshold = std::clamp(static_cast<float>(sPct) / 100.f, 0.05f, growThreshold * 0.45f);
        }
        if (mInt >= 0 && mInt <= 4) mode = static_cast<HashMode>(mInt);
        if (capInt >= 5 && capInt <= static_cast<int>(MAX_CAPACITY)) capacity = static_cast<size_t>(capInt);
        reset_storage();
    }

    /** @brief Switches collision-resolution mode and migrates all stored elements. */
    void setMode(HashMode newMode) {
        if (newMode == mode) return;
        this->enqueueOperation([this, newMode]() {
            rebuild_with_existing(newMode, capacity);
            lastFormula = std::string("Modo: ") + modeDisplayName(newMode);
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, newMode]() -> bool {
                this->setStatus(std::string("Estrategia cambiada a ") + modeDisplayName(newMode) + ".");
                return true;
            }, 0.35f));
        });
    }

    /** @brief Rehashes the table to prime capacity @p newCap and re-inserts existing keys. */
    void rehashTo(size_t newCap) {
        if (newCap < 5 || newCap > MAX_CAPACITY || newCap == capacity) return;
        this->enqueueOperation([this, newCap]() {
            size_t oldCap = capacity;
            rebuild_with_existing(mode, newCap);
            lastFormula = "Rehash manual: m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap);
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, oldCap, newCap]() -> bool {
                this->setStatus("Rehash completado: m = " + std::to_string(oldCap) + " -> " + std::to_string(newCap) + ".");
                return true;
            }, 0.4f));
        });
    }

    /** @brief Doubles capacity to the next prime >= 2*m. */
    void rehashGrowDouble() {
        size_t nextCap = growPrimeCapacity(capacity);
        if (nextCap != capacity) rehashTo(nextCap);
    }

    /** @brief Shrinks capacity to the largest prime <= m/2 (floored at MIN_CAPACITY). */
    void rehashShrinkHalf() {
        size_t prevCap = shrinkPrimeCapacity(capacity);
        if (prevCap != capacity) rehashTo(prevCap);
    }

    /** @brief Legacy alias forwarding to rehashGrowDouble(). */
    void rehashNextPrime() { rehashGrowDouble(); }

    void insert(T value) override {
        this->enqueueOperation([this, value]() { perform_insert(value); });
    }

    void insertImmediate(T value) override {
        size_t raw = computeRawHash(value);
        size_t base = h1(raw);

        if (isOpenAddressing()) {
            int firstTomb = -1;
            for (size_t i = 0; i < capacity; ++i) {
                size_t idx = probeIndex(raw, i);
                if (oaSlots[idx].state == SlotState::Occupied) {
                    if (this->isEqual(oaSlots[idx].data, value)) return;
                    collisionCount++;
                } else if (oaSlots[idx].state == SlotState::Deleted) {
                    if (firstTomb < 0) firstTomb = static_cast<int>(idx);
                } else {
                    size_t target = (firstTomb >= 0) ? static_cast<size_t>(firstTomb) : idx;
                    mark_oa_slot_occupied(target, value, false);
                    elementCount++;
                    if (!suppressAutoRehash && autoRehash && getLoadFactor() >= growThreshold && capacity < MAX_CAPACITY) {
                        rebuild_with_existing(mode, growPrimeCapacity(capacity));
                    }
                    return;
                }
            }
            if (firstTomb >= 0) {
                mark_oa_slot_occupied(static_cast<size_t>(firstTomb), value, false);
                elementCount++;
                if (!suppressAutoRehash && autoRehash && getLoadFactor() >= growThreshold && capacity < MAX_CAPACITY) {
                    rebuild_with_existing(mode, growPrimeCapacity(capacity));
                }
            } else if (!suppressAutoRehash && autoRehash && capacity < MAX_CAPACITY) {
                rebuild_with_existing(mode, growPrimeCapacity(capacity));
                insertImmediate(value);
            }
            return;
        }

        if (mode == HashMode::ChainingList) {
            auto& bucket = listBuckets[base];
            for (const auto& item : bucket.items) {
                if (this->isEqual(item.data, value)) return;
            }
            if (!bucket.items.empty()) collisionCount++;
            ChainItem ci;
            ci.data = value;
            ci.visual = std::make_unique<VisualNode>(formatValue(value), font, 22.f, this->nodeColor);
            bucket.items.push_back(std::move(ci));
            elementCount++;
            if (!suppressAutoRehash && autoRehash && getLoadFactor() >= growThreshold && capacity < MAX_CAPACITY) {
                rebuild_with_existing(mode, growPrimeCapacity(capacity));
            }
            return;
        }

        if (bstBuckets[base].root != nullptr) collisionCount++;
        bool inserted = false;
        bst_insert_immediate_rec(bstBuckets[base].root, value, inserted);
        if (inserted) {
            elementCount++;
            if (!suppressAutoRehash && autoRehash && getLoadFactor() >= growThreshold && capacity < MAX_CAPACITY) {
                rebuild_with_existing(mode, growPrimeCapacity(capacity));
            }
        }
    }

    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        if (isOpenAddressing()) {
            for (const auto& s : oaSlots) {
                if (s.state == SlotState::Occupied) out.push_back(formatValue(s.data));
            }
        } else if (mode == HashMode::ChainingList) {
            for (const auto& b : listBuckets) {
                for (const auto& item : b.items) out.push_back(formatValue(item.data));
            }
        } else {
            for (const auto& b : bstBuckets) {
                bst_export_rec(b.root, out);
            }
        }
        return out;
    }

    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    void clear() override {
        this->clearQueues();
        collisionCount = 0;
        reset_storage();
        lastFormula = "h(k) = k mod " + std::to_string(capacity);
        this->setStatus("Tabla Hash limpiada.");
    }

    void update(float dt) override {
        for (auto& s : oaSlots) { if (s.visual) s.visual->update(dt); }
        for (auto& b : listBuckets) {
            if (b.header) b.header->update(dt);
            for (auto& item : b.items) { if (item.visual) item.visual->update(dt); }
        }
        for (auto& b : bstBuckets) {
            if (b.header) b.header->update(dt);
            update_bst_anims(b.root, dt);
        }
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    void draw(sf::RenderWindow& window) override {
        update_positions();

        // Top canvas header summarizing strategy, load factor, collisions, and last hash probe.
        std::ostringstream oss;
        oss << modeDisplayName(mode) << "  |  m=" << capacity << "  n=" << elementCount
            << "  alpha=" << std::fixed << std::setprecision(2) << getLoadFactor()
            << "  Colisiones=" << collisionCount;
        sf::Text header(font, oss.str(), 17);
        sf::FloatRect hb = header.getLocalBounds();
        header.setOrigin({hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f});
        header.setPosition({780.f, 34.f});
        header.setFillColor(sf::Color(180, 225, 255));
        window.draw(header);

        sf::Text fText(font, lastFormula, 15);
        sf::FloatRect fb = fText.getLocalBounds();
        fText.setOrigin({fb.position.x + fb.size.x / 2.f, fb.position.y + fb.size.y / 2.f});
        fText.setPosition({780.f, 62.f});
        fText.setFillColor(sf::Color(245, 210, 120));
        window.draw(fText);

        if (isOpenAddressing()) {
            for (const auto& s : oaSlots) {
                if (s.visual) window.draw(*s.visual);
            }
            return;
        }

        if (mode == HashMode::ChainingList) {
            for (const auto& b : listBuckets) {
                if (b.header) window.draw(*b.header);
                if (b.items.empty() && b.header) {
                    sf::Vector2f hp = b.header->getPosition();
                    DrawUtils::drawArrow(window, hp, hp + sf::Vector2f(58.f, 0.f), sf::Color(115, 130, 155, 180), 28.f, 2.f, 7.f);
                    sf::Text nt(font, "NULL", 12);
                    nt.setPosition(hp + sf::Vector2f(64.f, -8.f));
                    nt.setFillColor(sf::Color(125, 140, 165));
                    window.draw(nt);
                    continue;
                }
                for (size_t k = 0; k < b.items.size(); ++k) {
                    if (!b.items[k].visual || b.items[k].visual->getOpacity() == 0) continue;
                    sf::Vector2f from = (k == 0) ? b.header->getPosition() : b.items[k - 1].visual->getPosition();
                    float startOff = (k == 0) ? 28.f : 22.f;
                    DrawUtils::drawArrow(window, from, b.items[k].visual->getPosition(),
                                         sf::Color(175, 200, 235, b.items[k].visual->getOpacity()), startOff, 24.f, 8.f);
                    window.draw(*b.items[k].visual);
                    if (k + 1 == b.items.size()) {
                        sf::Vector2f ep = b.items[k].visual->getPosition();
                        DrawUtils::drawArrow(window, ep, ep + sf::Vector2f(48.f, 0.f), sf::Color(135, 150, 175, 190), 22.f, 2.f, 7.f);
                        sf::Text nt(font, "NULL", 11);
                        nt.setPosition(ep + sf::Vector2f(52.f, -7.f));
                        nt.setFillColor(sf::Color(135, 150, 175));
                        window.draw(nt);
                    }
                }
            }
            return;
        }

        // ChainingBST
        for (const auto& b : bstBuckets) {
            if (b.header) window.draw(*b.header);
            if (!b.root) {
                if (b.header) {
                    sf::Vector2f hp = b.header->getPosition();
                    sf::Text nt(font, "NULL", 11);
                    sf::FloatRect nb = nt.getLocalBounds();
                    nt.setOrigin({nb.position.x + nb.size.x / 2.f, nb.position.y + nb.size.y / 2.f});
                    nt.setPosition({hp.x, hp.y + 38.f});
                    nt.setFillColor(sf::Color(120, 135, 155));
                    window.draw(nt);
                }
            } else {
                if (b.header && b.root->visual.getOpacity() > 0) {
                    DrawUtils::drawArrow(window, b.header->getPosition(), b.root->visual.getPosition(),
                                         sf::Color(180, 205, 235, b.root->visual.getOpacity()), 21.f, 24.f, 8.f);
                }
                draw_bst_bucket(window, b.root);
            }
        }
    }
};
