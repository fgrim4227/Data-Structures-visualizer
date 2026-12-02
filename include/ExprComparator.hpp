/**
 * @file ExprComparator.hpp
 * @brief Lexer, recursive-descent parser, and AST evaluator for custom comparators.
 *
 * Allows users to enter runtime comparator expressions cmp(a, b) such as:
 *   - "a < b"
 *   - "a > b"
 *   - "abs(a) < abs(b)"
 *   - "(a % 10) < (b % 10)"
 *   - "len(a) < len(b) || (len(a) == len(b) && a < b)"
 *
 * Grammar precedence (lowest to highest):
 *   or (||) -> and (&&) -> equality (==, !=) -> relational (<, <=, >, >=) ->
 *   additive (+, -) -> multiplicative (*, /, %) -> unary (-, !) -> primary.
 */
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <cmath>
#include <cctype>
#include <type_traits>
#include "ValueUtils.hpp"

namespace ExprComp {

/**
 * @brief Dynamically typed intermediate value produced during AST evaluation.
 *
 * Strings also populate @c num with their length so numeric operators have a
 * well-defined fallback if mixed with string operands.
 */
struct Value {
    bool isString = false;
    double num = 0.0;
    std::string str;

    static Value fromNum(double n) { return Value{false, n, ""}; }
    static Value fromBool(bool b) { return Value{false, b ? 1.0 : 0.0, ""}; }
    static Value fromStr(const std::string& s) { return Value{true, static_cast<double>(s.size()), s}; }
    bool asBool() const { return isString ? !str.empty() : (std::abs(num) > 1e-12); }
};

/** @brief Converts a strongly typed element (int, double, or std::string) into an ExprComp::Value. */
template <typename T>
inline Value toExprValue(const T& x) {
    if constexpr (std::is_same_v<T, std::string>) {
        return Value::fromStr(x);
    } else {
        return Value::fromNum(static_cast<double>(x));
    }
}

/** @brief Lexical token kinds recognized by Parser::tokenize(). */
enum class TokType {
    End, Number, Ident,
    LParen, RParen,
    Plus, Minus, Star, Slash, Percent,
    Lt, Le, Gt, Ge, Eq, Neq,
    And, Or, Not
};

/** @brief Single lexical token with its source text, parsed numeric value, and character offset. */
struct Token {
    TokType type;
    std::string text;
    double numVal = 0.0;
    size_t pos = 0;
};

/**
 * @brief Node in the comparator Abstract Syntax Tree (AST).
 */
struct ExprNode {
    enum class Kind {
        Number, VarA, VarB,
        UnaryNeg, UnaryNot,
        FuncLen, FuncAbs,
        Binary
    };

    Kind kind;
    TokType op = TokType::End;
    double numVal = 0.0;
    std::shared_ptr<ExprNode> left;
    std::shared_ptr<ExprNode> right;

    /**
     * @brief Recursively evaluates this AST subtree for operands @p a and @p b.
     *
     * Logical && and || short-circuit; division/modulo by zero safely yield 0;
     * relational operators compare lexicographically when both operands are strings
     * and numerically (with 1e-9 epsilon for ==/!=) otherwise.
     */
    Value eval(const Value& a, const Value& b) const {
        switch (kind) {
            case Kind::Number: return Value::fromNum(numVal);
            case Kind::VarA: return a;
            case Kind::VarB: return b;
            case Kind::UnaryNeg: {
                Value v = left->eval(a, b);
                return Value::fromNum(-v.num);
            }
            case Kind::UnaryNot: {
                Value v = left->eval(a, b);
                return Value::fromBool(!v.asBool());
            }
            case Kind::FuncLen: {
                Value v = left->eval(a, b);
                if (v.isString) return Value::fromNum(static_cast<double>(v.str.size()));
                return Value::fromNum(static_cast<double>(formatValue(v.num).size()));
            }
            case Kind::FuncAbs: {
                Value v = left->eval(a, b);
                return Value::fromNum(std::abs(v.num));
            }
            case Kind::Binary: {
                if (op == TokType::And) {
                    return Value::fromBool(left->eval(a, b).asBool() && right->eval(a, b).asBool());
                }
                if (op == TokType::Or) {
                    return Value::fromBool(left->eval(a, b).asBool() || right->eval(a, b).asBool());
                }
                Value L = left->eval(a, b);
                Value R = right->eval(a, b);
                bool bothStr = (L.isString && R.isString);
                switch (op) {
                    case TokType::Plus:    return Value::fromNum(L.num + R.num);
                    case TokType::Minus:   return Value::fromNum(L.num - R.num);
                    case TokType::Star:    return Value::fromNum(L.num * R.num);
                    case TokType::Slash:   return Value::fromNum(std::abs(R.num) > 1e-12 ? (L.num / R.num) : 0.0);
                    case TokType::Percent: {
                        long long ri = static_cast<long long>(R.num);
                        if (ri == 0) return Value::fromNum(0.0);
                        return Value::fromNum(static_cast<double>(static_cast<long long>(L.num) % ri));
                    }
                    case TokType::Lt:  return Value::fromBool(bothStr ? (L.str < R.str)  : (L.num < R.num));
                    case TokType::Le:  return Value::fromBool(bothStr ? (L.str <= R.str) : (L.num <= R.num));
                    case TokType::Gt:  return Value::fromBool(bothStr ? (L.str > R.str)  : (L.num > R.num));
                    case TokType::Ge:  return Value::fromBool(bothStr ? (L.str >= R.str) : (L.num >= R.num));
                    case TokType::Eq:  return Value::fromBool(bothStr ? (L.str == R.str) : (std::abs(L.num - R.num) < 1e-9));
                    case TokType::Neq: return Value::fromBool(bothStr ? (L.str != R.str) : (std::abs(L.num - R.num) >= 1e-9));
                    default: return Value::fromBool(false);
                }
            }
        }
        return Value::fromBool(false);
    }

    /** @brief Formats the AST as a fully parenthesized string for UI preview and debugging. */
    std::string toASTString() const {
        auto opStr = [](TokType t) -> std::string {
            switch (t) {
                case TokType::Plus: return "+"; case TokType::Minus: return "-";
                case TokType::Star: return "*"; case TokType::Slash: return "/";
                case TokType::Percent: return "%";
                case TokType::Lt: return "<"; case TokType::Le: return "<=";
                case TokType::Gt: return ">"; case TokType::Ge: return ">=";
                case TokType::Eq: return "=="; case TokType::Neq: return "!=";
                case TokType::And: return "&&"; case TokType::Or: return "||";
                default: return "?";
            }
        };
        switch (kind) {
            case Kind::Number: return formatValue(numVal);
            case Kind::VarA: return "a";
            case Kind::VarB: return "b";
            case Kind::UnaryNeg: return "(-" + left->toASTString() + ")";
            case Kind::UnaryNot: return "(!" + left->toASTString() + ")";
            case Kind::FuncLen: return "len(" + left->toASTString() + ")";
            case Kind::FuncAbs: return "abs(" + left->toASTString() + ")";
            case Kind::Binary: return "(" + left->toASTString() + " " + opStr(op) + " " + right->toASTString() + ")";
        }
        return "";
    }
};

/**
 * @brief Lexer and recursive-descent parser that compiles an expression string into an ExprNode AST.
 */
class Parser {
private:
    std::vector<Token> tokens;
    size_t idx = 0;
    std::string errorMsg;

    const Token& peek() const { return tokens[idx]; }
    const Token& advance() { return tokens[idx++]; }

    bool match(TokType t) {
        if (peek().type == t) {
            idx++;
            return true;
        }
        return false;
    }

    /** @brief Scans @p src into @c tokens, appending a sentinel TokType::End token. */
    bool tokenize(const std::string& src) {
        tokens.clear();
        size_t i = 0;
        while (i < src.size()) {
            if (std::isspace(static_cast<unsigned char>(src[i]))) { i++; continue; }
            size_t start = i;
            char c = src[i];

            if (std::isdigit(static_cast<unsigned char>(c)) || (c == '.' && i + 1 < src.size() && std::isdigit(static_cast<unsigned char>(src[i + 1])))) {
                bool dot = false;
                while (i < src.size() && (std::isdigit(static_cast<unsigned char>(src[i])) || (src[i] == '.' && !dot))) {
                    if (src[i] == '.') dot = true;
                    i++;
                }
                std::string numStr = src.substr(start, i - start);
                tokens.push_back({TokType::Number, numStr, std::stod(numStr), start});
                continue;
            }
            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) i++;
                tokens.push_back({TokType::Ident, src.substr(start, i - start), 0.0, start});
                continue;
            }
            auto twoChar = [&](const char* sym, TokType t) -> bool {
                if (i + 1 < src.size() && src[i] == sym[0] && src[i + 1] == sym[1]) {
                    tokens.push_back({t, sym, 0.0, start});
                    i += 2;
                    return true;
                }
                return false;
            };
            if (twoChar("<=", TokType::Le) || twoChar(">=", TokType::Ge) ||
                twoChar("==", TokType::Eq) || twoChar("!=", TokType::Neq) ||
                twoChar("&&", TokType::And) || twoChar("||", TokType::Or)) {
                continue;
            }

            i++;
            switch (c) {
                case '(': tokens.push_back({TokType::LParen, "(", 0.0, start}); break;
                case ')': tokens.push_back({TokType::RParen, ")", 0.0, start}); break;
                case '+': tokens.push_back({TokType::Plus, "+", 0.0, start}); break;
                case '-': tokens.push_back({TokType::Minus, "-", 0.0, start}); break;
                case '*': tokens.push_back({TokType::Star, "*", 0.0, start}); break;
                case '/': tokens.push_back({TokType::Slash, "/", 0.0, start}); break;
                case '%': tokens.push_back({TokType::Percent, "%", 0.0, start}); break;
                case '<': tokens.push_back({TokType::Lt, "<", 0.0, start}); break;
                case '>': tokens.push_back({TokType::Gt, ">", 0.0, start}); break;
                case '!': tokens.push_back({TokType::Not, "!", 0.0, start}); break;
                default:
                    errorMsg = "Caracter inesperado '" + std::string(1, c) + "' en pos " + std::to_string(start);
                    return false;
            }
        }
        tokens.push_back({TokType::End, "", 0.0, src.size()});
        return true;
    }

    // Recursive-descent precedence levels (lowest to highest):
    // parseOr -> parseAnd -> parseEquality -> parseRelational ->
    // parseAdditive -> parseMultiplicative -> parseUnary -> parsePrimary.
    std::shared_ptr<ExprNode> parseOr() {
        auto left = parseAnd();
        while (left && match(TokType::Or)) {
            auto right = parseAnd();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = TokType::Or; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseAnd() {
        auto left = parseEquality();
        while (left && match(TokType::And)) {
            auto right = parseEquality();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = TokType::And; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseEquality() {
        auto left = parseRelational();
        while (left && (peek().type == TokType::Eq || peek().type == TokType::Neq)) {
            TokType op = advance().type;
            auto right = parseRelational();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = op; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseRelational() {
        auto left = parseAdditive();
        while (left && (peek().type == TokType::Lt || peek().type == TokType::Le ||
                        peek().type == TokType::Gt || peek().type == TokType::Ge)) {
            TokType op = advance().type;
            auto right = parseAdditive();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = op; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseAdditive() {
        auto left = parseMultiplicative();
        while (left && (peek().type == TokType::Plus || peek().type == TokType::Minus)) {
            TokType op = advance().type;
            auto right = parseMultiplicative();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = op; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseMultiplicative() {
        auto left = parseUnary();
        while (left && (peek().type == TokType::Star || peek().type == TokType::Slash || peek().type == TokType::Percent)) {
            TokType op = advance().type;
            auto right = parseUnary();
            if (!right) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Binary; n->op = op; n->left = left; n->right = right;
            left = n;
        }
        return left;
    }

    std::shared_ptr<ExprNode> parseUnary() {
        if (match(TokType::Minus)) {
            auto sub = parseUnary();
            if (!sub) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::UnaryNeg; n->left = sub;
            return n;
        }
        if (match(TokType::Not)) {
            auto sub = parseUnary();
            if (!sub) return nullptr;
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::UnaryNot; n->left = sub;
            return n;
        }
        return parsePrimary();
    }

    std::shared_ptr<ExprNode> parsePrimary() {
        if (match(TokType::LParen)) {
            auto inner = parseOr();
            if (!inner) return nullptr;
            if (!match(TokType::RParen)) {
                errorMsg = "Se esperaba ')' en pos " + std::to_string(peek().pos);
                return nullptr;
            }
            return inner;
        }
        if (peek().type == TokType::Number) {
            auto n = std::make_shared<ExprNode>();
            n->kind = ExprNode::Kind::Number;
            n->numVal = advance().numVal;
            return n;
        }
        if (peek().type == TokType::Ident) {
            Token tok = advance();
            if (tok.text == "a") {
                auto n = std::make_shared<ExprNode>(); n->kind = ExprNode::Kind::VarA; return n;
            }
            if (tok.text == "b") {
                auto n = std::make_shared<ExprNode>(); n->kind = ExprNode::Kind::VarB; return n;
            }
            if (tok.text == "len" || tok.text == "abs") {
                if (!match(TokType::LParen)) {
                    errorMsg = "Se esperaba '(' despues de '" + tok.text + "'";
                    return nullptr;
                }
                auto arg = parseOr();
                if (!arg) return nullptr;
                if (!match(TokType::RParen)) {
                    errorMsg = "Se esperaba ')' cerrando '" + tok.text + "(...)'";
                    return nullptr;
                }
                auto n = std::make_shared<ExprNode>();
                n->kind = (tok.text == "len") ? ExprNode::Kind::FuncLen : ExprNode::Kind::FuncAbs;
                n->left = arg;
                return n;
            }
            errorMsg = "Identificador desconocido '" + tok.text + "' (usa a, b, len(), abs())";
            return nullptr;
        }
        errorMsg = "Expresion incompleta cerca de pos " + std::to_string(peek().pos);
        return nullptr;
    }

public:
    /** @brief Output of Parser::parse(), holding the compiled AST root or an error message. */
    struct Result {
        bool valid = false;
        std::shared_ptr<ExprNode> root;
        std::string message;
        std::string astPreview;
    };

    /**
     * @brief Tokenizes, parses, and validates a comparator expression.
     *
     * Rejects empty input, syntax errors, trailing tokens, and non-irreflexive
     * relations (e.g. "a <= b") that would violate strict weak ordering.
     */
    Result parse(const std::string& expr) {
        Result res;
        errorMsg.clear();
        idx = 0;

        if (!tokenize(expr)) {
            res.message = errorMsg;
            return res;
        }
        if (tokens.size() <= 1) {
            res.message = "La expresion esta vacia.";
            return res;
        }

        res.root = parseOr();
        if (!res.root) {
            res.message = errorMsg.empty() ? "Error de sintaxis." : errorMsg;
            return res;
        }
        if (peek().type != TokType::End) {
            res.message = "Token sobrante '" + peek().text + "' en pos " + std::to_string(peek().pos);
            res.root.reset();
            return res;
        }

        // Strict weak ordering check: irreflexivity requires cmp(x, x) == false.
        // Without this, BST/AVL/heap invariants break (e.g. infinite loops or wrong ordering).
        Value sampleNum = Value::fromNum(5.0);
        Value sampleStr = Value::fromStr("hola");
        if (res.root->eval(sampleNum, sampleNum).asBool() || res.root->eval(sampleStr, sampleStr).asBool()) {
            res.message = "Debe ser orden estricto: cmp(x, x) debe ser falso (usa '<' o '>', no '<=').";
            res.root.reset();
            return res;
        }

        res.valid = true;
        res.astPreview = res.root->toASTString();
        res.message = "AST valido: " + res.astPreview;
        return res;
    }
};

/**
 * @brief Compiles @p expr into a typed comparator functor suitable for ordered structures.
 *
 * Falls back to standard @c a < b if parsing or validation fails.
 * @param expr      Expression string using variables a and b.
 * @param outStatus Receives either the AST preview or a human-readable error message.
 * @param outValid  Set to true if compilation succeeded.
 */
template <typename T>
inline std::function<bool(const T&, const T&)> compileComparator(const std::string& expr, std::string& outStatus, bool& outValid) {
    Parser parser;
    auto res = parser.parse(expr);
    outStatus = res.message;
    outValid = res.valid;
    if (!res.valid || !res.root) {
        return [](const T& a, const T& b) { return a < b; };
    }
    auto ast = res.root;
    return [ast](const T& a, const T& b) -> bool {
        return ast->eval(toExprValue(a), toExprValue(b)).asBool();
    };
}

} // namespace ExprComp
