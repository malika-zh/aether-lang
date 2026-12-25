#pragma once

#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace aether {

// ================= LEXER =================

enum class TokenType {
    LET,
    FN,
    RETURN,
    PRINT,
    IF,
    ELSE,
    WHILE,
    IDENT,
    NUMBER,
    EQUAL,
    EQ_EQ,
    BANG_EQ,
    LT,
    LTE,
    GT,
    GTE,
    PLUS,
    MINUS,
    STAR,
    SLASH,
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    COMMA,
    SEMICOLON,
    END_OF_FILE,
    UNKNOWN
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

inline std::vector<Token> tokenize(const std::string& src) {
    std::vector<Token> tokens;
    size_t i = 0;
    int line = 1;
    int col = 1;

    while (i < src.size()) {
        char c = src[i];

        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
            col++;
            continue;
        }
        if (c == '\n') {
            line++;
            col = 1;
            i++;
            continue;
        }

        if (c == '/' && i + 1 < src.size() && src[i + 1] == '/') {
            while (i < src.size() && src[i] != '\n') {
                i++;
                col++;
            }
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i;
            int startCol = col;
            while (i < src.size() &&
                   (std::isdigit(static_cast<unsigned char>(src[i])) || src[i] == '.')) {
                i++;
                col++;
            }
            tokens.push_back({TokenType::NUMBER, src.substr(start, i - start), line, startCol});
            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            size_t start = i;
            int startCol = col;
            while (i < src.size() &&
                   (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) {
                i++;
                col++;
            }
            std::string word = src.substr(start, i - start);
            TokenType t = TokenType::IDENT;
            if (word == "let") t = TokenType::LET;
            else if (word == "fn") t = TokenType::FN;
            else if (word == "return") t = TokenType::RETURN;
            else if (word == "print") t = TokenType::PRINT;
            else if (word == "if") t = TokenType::IF;
            else if (word == "else") t = TokenType::ELSE;
            else if (word == "while") t = TokenType::WHILE;
            tokens.push_back({t, word, line, startCol});
            continue;
        }

        if (i + 1 < src.size()) {
            std::string two = src.substr(i, 2);
            TokenType twoType = TokenType::UNKNOWN;
            if (two == "==") twoType = TokenType::EQ_EQ;
            else if (two == "!=") twoType = TokenType::BANG_EQ;
            else if (two == "<=") twoType = TokenType::LTE;
            else if (two == ">=") twoType = TokenType::GTE;
            if (twoType != TokenType::UNKNOWN) {
                tokens.push_back({twoType, two, line, col});
                i += 2;
                col += 2;
                continue;
            }
        }

        TokenType single = TokenType::UNKNOWN;
        switch (c) {
            case '=': single = TokenType::EQUAL; break;
            case '<': single = TokenType::LT; break;
            case '>': single = TokenType::GT; break;
            case '+': single = TokenType::PLUS; break;
            case '-': single = TokenType::MINUS; break;
            case '*': single = TokenType::STAR; break;
            case '/': single = TokenType::SLASH; break;
            case '(': single = TokenType::LPAREN; break;
            case ')': single = TokenType::RPAREN; break;
            case '{': single = TokenType::LBRACE; break;
            case '}': single = TokenType::RBRACE; break;
            case ',': single = TokenType::COMMA; break;
            case ';': single = TokenType::SEMICOLON; break;
            default: break;
        }

        tokens.push_back({single, std::string(1, c), line, col});
        i++;
        col++;
    }

    tokens.push_back({TokenType::END_OF_FILE, "", line, col});
    return tokens;
}

// ================= SI DIMENSIONS =================

struct Dim {
    int m = 0;
    int s = 0;
    int kg = 0;

    bool operator==(const Dim& o) const { return m == o.m && s == o.s && kg == o.kg; }
    bool operator!=(const Dim& o) const { return !(*this == o); }

    Dim mul(const Dim& o) const { return {m + o.m, s + o.s, kg + o.kg}; }
    Dim div(const Dim& o) const { return {m - o.m, s - o.s, kg - o.kg}; }

    std::string toString() const {
        std::string out;
        auto addPart = [&](const std::string& unit, int exp) {
            if (exp == 0) return;
            if (!out.empty()) out += "*";
            out += unit;
            if (exp != 1) out += "^" + std::to_string(exp);
        };
        addPart("m", m);
        addPart("s", s);
        addPart("kg", kg);
        return out.empty() ? "scalar" : out;
    }
};

// ================= DIAGNOSTICS =================

inline std::string formatDiagnostic(
    const std::string& source,
    const std::string& kind,
    int line,
    int col,
    int length,
    const std::string& message
) {
    std::istringstream iss(source);
    std::string lineText;
    int cur = 1;
    while (std::getline(iss, lineText)) {
        if (cur == line) break;
        cur++;
    }
    if (!lineText.empty() && lineText.back() == '\r') lineText.pop_back();

    int safeCol = col < 1 ? 1 : col;
    int safeLen = length < 1 ? 1 : length;

    std::ostringstream oss;
    oss << kind << " [" << line << ":" << safeCol << "]: " << message << "\n";
    oss << "  " << line << " | " << lineText << "\n";
    oss << "    | " << std::string(static_cast<size_t>(safeCol - 1), ' ')
        << std::string(static_cast<size_t>(safeLen), '^') << "\n";
    return oss.str();
}

// ================= AST =================

struct Expr {
    int line = 1;
    int col = 1;
    int length = 1;
    virtual ~Expr() = default;
};

struct NumberExpr : Expr {
    double value;
    Dim dim;
    NumberExpr(double v, Dim d, int ln, int c, int len) : value(v), dim(d) {
        line = ln; col = c; length = len;
    }
};

struct VarExpr : Expr {
    std::string name;
    VarExpr(std::string n, int ln, int c, int len) : name(std::move(n)) {
        line = ln; col = c; length = len;
    }
};

struct UnaryExpr : Expr {
    TokenType op;
    std::unique_ptr<Expr> right;
    UnaryExpr(TokenType o, std::unique_ptr<Expr> r, int ln, int c)
        : op(o), right(std::move(r)) {
        line = ln; col = c; length = 1;
    }
};

struct BinaryExpr : Expr {
    TokenType op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    BinaryExpr(TokenType o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r, int ln, int c)
        : op(o), left(std::move(l)), right(std::move(r)) {
        line = ln; col = c; length = 1;
    }
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<std::unique_ptr<Expr>> args;
    CallExpr(std::string name, std::vector<std::unique_ptr<Expr>> a, int ln, int c, int len)
        : callee(std::move(name)), args(std::move(a)) {
        line = ln; col = c; length = len;
    }
};

struct Stmt {
    virtual ~Stmt() = default;
};

struct LetStmt : Stmt {
    std::string name;
    std::unique_ptr<Expr> expr;
    LetStmt(std::string n, std::unique_ptr<Expr> e) : name(std::move(n)), expr(std::move(e)) {}
};

struct AssignStmt : Stmt {
    std::string name;
    std::unique_ptr<Expr> expr;
    AssignStmt(std::string n, std::unique_ptr<Expr> e) : name(std::move(n)), expr(std::move(e)) {}
};

struct PrintStmt : Stmt {
    std::unique_ptr<Expr> expr;
    explicit PrintStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expr;
    explicit ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

struct ReturnStmt : Stmt {
    std::unique_ptr<Expr> expr;
    explicit ReturnStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

struct BlockStmt : Stmt {
    std::vector<std::unique_ptr<Stmt>> statements;
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> cond;
    std::unique_ptr<BlockStmt> thenBranch;
    std::unique_ptr<BlockStmt> elseBranch;
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr> cond;
    std::unique_ptr<BlockStmt> body;
};

struct FnDeclStmt : Stmt {
    std::string name;
    std::vector<std::string> params;
    std::unique_ptr<BlockStmt> body;
};

// ================= PARSER =================

class Parser {
public:
    Parser(const std::vector<Token>& tokens, const std::string& source)
        : tokens_(tokens), source_(source), pos_(0) {}

    std::vector<std::unique_ptr<Stmt>> parseProgram() {
        std::vector<std::unique_ptr<Stmt>> statements;
        while (!match(TokenType::END_OF_FILE)) {
            statements.push_back(parseStatement());
        }
        return statements;
    }

private:
    const std::vector<Token>& tokens_;
    const std::string& source_;
    size_t pos_;

    const Token& peek() const { return tokens_[pos_]; }
    bool match(TokenType type) const { return peek().type == type; }

    const Token& advance() {
        const Token& t = tokens_[pos_];
        if (pos_ + 1 < tokens_.size()) pos_++;
        return t;
    }

    const Token& expect(TokenType type, const std::string& msg) {
        if (!match(type)) {
            const Token& t = peek();
            throw std::runtime_error(formatDiagnostic(
                source_, "ParseError", t.line, t.column,
                static_cast<int>(t.lexeme.size()), msg
            ));
        }
        return advance();
    }

    std::unique_ptr<BlockStmt> parseBlock() {
        expect(TokenType::LBRACE, "expected '{'");
        auto block = std::make_unique<BlockStmt>();
        while (!match(TokenType::RBRACE) && !match(TokenType::END_OF_FILE)) {
            block->statements.push_back(parseStatement());
        }
        expect(TokenType::RBRACE, "expected '}'");
        return block;
    }

    std::unique_ptr<Stmt> parseStatement() {
        if (match(TokenType::FN)) {
            advance();
            std::string name = expect(TokenType::IDENT, "expected function name").lexeme;
            expect(TokenType::LPAREN, "expected '(' after function name");
            std::vector<std::string> params;
            if (!match(TokenType::RPAREN)) {
                do {
                    params.push_back(expect(TokenType::IDENT, "expected parameter name").lexeme);
                } while (match(TokenType::COMMA) && (advance(), true));
            }
            expect(TokenType::RPAREN, "expected ')' after parameters");
            auto body = parseBlock();
            auto fn = std::make_unique<FnDeclStmt>();
            fn->name = std::move(name);
            fn->params = std::move(params);
            fn->body = std::move(body);
            return fn;
        }

        if (match(TokenType::RETURN)) {
            advance();
            std::unique_ptr<Expr> expr;
            if (!match(TokenType::SEMICOLON)) expr = parseExpr();
            expect(TokenType::SEMICOLON, "expected ';'");
            return std::make_unique<ReturnStmt>(std::move(expr));
        }

        if (match(TokenType::LET)) {
            advance();
            std::string name = expect(TokenType::IDENT, "expected variable name").lexeme;
            expect(TokenType::EQUAL, "expected '='");
            auto expr = parseExpr();
            expect(TokenType::SEMICOLON, "expected ';'");
            return std::make_unique<LetStmt>(name, std::move(expr));
        }

        if (match(TokenType::PRINT)) {
            advance();
            auto expr = parseExpr();
            expect(TokenType::SEMICOLON, "expected ';'");
            return std::make_unique<PrintStmt>(std::move(expr));
        }

        if (match(TokenType::IF)) {
            advance();
            expect(TokenType::LPAREN, "expected '(' after if");
            auto cond = parseExpr();
            expect(TokenType::RPAREN, "expected ')' after condition");
            auto stmt = std::make_unique<IfStmt>();
            stmt->cond = std::move(cond);
            stmt->thenBranch = parseBlock();
            if (match(TokenType::ELSE)) {
                advance();
                stmt->elseBranch = parseBlock();
            }
            return stmt;
        }

        if (match(TokenType::WHILE)) {
            advance();
            expect(TokenType::LPAREN, "expected '(' after while");
            auto cond = parseExpr();
            expect(TokenType::RPAREN, "expected ')' after condition");
            auto stmt = std::make_unique<WhileStmt>();
            stmt->cond = std::move(cond);
            stmt->body = parseBlock();
            return stmt;
        }

        if (match(TokenType::IDENT) && pos_ + 1 < tokens_.size() && tokens_[pos_ + 1].type == TokenType::EQUAL) {
            Token id = advance();
            advance(); // '='
            auto expr = parseExpr();
            expect(TokenType::SEMICOLON, "expected ';'");
            return std::make_unique<AssignStmt>(id.lexeme, std::move(expr));
        }

        auto expr = parseExpr();
        expect(TokenType::SEMICOLON, "expected ';'");
        return std::make_unique<ExprStmt>(std::move(expr));
    }

    std::unique_ptr<Expr> parseExpr() { return parseComparison(); }

    std::unique_ptr<Expr> parseComparison() {
        auto expr = parseAddSub();
        while (match(TokenType::EQ_EQ) || match(TokenType::BANG_EQ) ||
               match(TokenType::LT) || match(TokenType::LTE) ||
               match(TokenType::GT) || match(TokenType::GTE)) {
            Token opTok = advance();
            auto right = parseAddSub();
            expr = std::make_unique<BinaryExpr>(
                opTok.type, std::move(expr), std::move(right), opTok.line, opTok.column
            );
        }
        return expr;
    }

    std::unique_ptr<Expr> parseAddSub() {
        auto expr = parseMulDiv();
        while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
            Token opTok = advance();
            auto right = parseMulDiv();
            expr = std::make_unique<BinaryExpr>(
                opTok.type, std::move(expr), std::move(right), opTok.line, opTok.column
            );
        }
        return expr;
    }

    std::unique_ptr<Expr> parseMulDiv() {
        auto expr = parseUnary();
        while (match(TokenType::STAR) || match(TokenType::SLASH)) {
            Token opTok = advance();
            auto right = parseUnary();
            expr = std::make_unique<BinaryExpr>(
                opTok.type, std::move(expr), std::move(right), opTok.line, opTok.column
            );
        }
        return expr;
    }

    std::unique_ptr<Expr> parseUnary() {
        if (match(TokenType::MINUS)) {
            Token opTok = advance();
            auto right = parseUnary();
            return std::make_unique<UnaryExpr>(TokenType::MINUS, std::move(right), opTok.line, opTok.column);
        }
        return parsePrimary();
    }

    std::unique_ptr<Expr> parsePrimary() {
        if (match(TokenType::NUMBER)) {
            Token numTok = advance();
            double val = std::stod(numTok.lexeme);
            int totalLen = static_cast<int>(numTok.lexeme.size());
            Dim dim;
            if (match(TokenType::IDENT)) {
                const Token& u = peek();
                if (u.lexeme == "m") { dim.m = 1; totalLen += 2; advance(); }
                else if (u.lexeme == "s") { dim.s = 1; totalLen += 2; advance(); }
                else if (u.lexeme == "kg") { dim.kg = 1; totalLen += 3; advance(); }
            }
            return std::make_unique<NumberExpr>(val, dim, numTok.line, numTok.column, totalLen);
        }

        if (match(TokenType::IDENT)) {
            Token id = advance();
            if (match(TokenType::LPAREN)) {
                advance();
                std::vector<std::unique_ptr<Expr>> args;
                if (!match(TokenType::RPAREN)) {
                    do {
                        args.push_back(parseExpr());
                    } while (match(TokenType::COMMA) && (advance(), true));
                }
                expect(TokenType::RPAREN, "expected ')' after arguments");
                return std::make_unique<CallExpr>(
                    id.lexeme, std::move(args), id.line, id.column, static_cast<int>(id.lexeme.size())
                );
            }
            return std::make_unique<VarExpr>(id.lexeme, id.line, id.column, static_cast<int>(id.lexeme.size()));
        }

        if (match(TokenType::LPAREN)) {
            advance();
            auto expr = parseExpr();
            expect(TokenType::RPAREN, "expected ')'");
            return expr;
        }

        const Token& t = peek();
        throw std::runtime_error(formatDiagnostic(
            source_, "ParseError", t.line, t.column,
            static_cast<int>(t.lexeme.size()), "expected expression"
        ));
    }
};

// ================= BYTECODE & DISASSEMBLER =================

enum class OpCode {
    CONSTANT,
    NEG,
    LOAD_GLOBAL,
    STORE_GLOBAL,
    LOAD_LOCAL,
    STORE_LOCAL,
    ADD,
    SUB,
    MUL,
    DIV,
    EQ,
    NEQ,
    LT,
    LTE,
    GT,
    GTE,
    JUMP,
    JUMP_IF_FALSE,
    CALL,
    RETURN,
    PRINT,
    POP
};

struct Instruction {
    OpCode op;
    int operand = 0;
};

struct Chunk {
    std::vector<Instruction> code;
    std::vector<double> constants;
    std::vector<std::string> names;
};

struct FunctionObject {
    std::string name;
    int arity = 0;
    int localCount = 0;
    Chunk chunk;
};

struct ProgramBytecode {
    Chunk mainChunk;
    std::vector<FunctionObject> functions;
};

inline const char* opName(OpCode op) {
    switch (op) {
        case OpCode::CONSTANT: return "CONSTANT";
        case OpCode::NEG: return "NEG";
        case OpCode::LOAD_GLOBAL: return "LOAD_GLOBAL";
        case OpCode::STORE_GLOBAL: return "STORE_GLOBAL";
        case OpCode::LOAD_LOCAL: return "LOAD_LOCAL";
        case OpCode::STORE_LOCAL: return "STORE_LOCAL";
        case OpCode::ADD: return "ADD";
        case OpCode::SUB: return "SUB";
        case OpCode::MUL: return "MUL";
        case OpCode::DIV: return "DIV";
        case OpCode::EQ: return "EQ";
        case OpCode::NEQ: return "NEQ";
        case OpCode::LT: return "LT";
        case OpCode::LTE: return "LTE";
        case OpCode::GT: return "GT";
        case OpCode::GTE: return "GTE";
        case OpCode::JUMP: return "JUMP";
        case OpCode::JUMP_IF_FALSE: return "JUMP_IF_FALSE";
        case OpCode::CALL: return "CALL";
        case OpCode::RETURN: return "RETURN";
        case OpCode::PRINT: return "PRINT";
        case OpCode::POP: return "POP";
    }
    return "UNKNOWN";
}

inline void disassembleChunk(const std::string& label, const Chunk& chunk, std::ostream& out) {
    out << "=== " << label << " ===\n";
    for (size_t i = 0; i < chunk.code.size(); i++) {
        const Instruction& ins = chunk.code[i];
        out << std::setw(4) << std::setfill('0') << i << "  "
            << std::left << std::setw(15) << std::setfill(' ') << opName(ins.op);
        if (ins.op == OpCode::CONSTANT && ins.operand < static_cast<int>(chunk.constants.size())) {
            out << ins.operand << "  ; " << chunk.constants[ins.operand];
        } else if ((ins.op == OpCode::LOAD_GLOBAL || ins.op == OpCode::STORE_GLOBAL) &&
                   ins.operand < static_cast<int>(chunk.names.size())) {
            out << ins.operand << "  ; " << chunk.names[ins.operand];
        } else if (ins.op == OpCode::JUMP || ins.op == OpCode::JUMP_IF_FALSE) {
            out << "-> " << ins.operand;
        } else if (ins.op == OpCode::CALL || ins.op == OpCode::LOAD_LOCAL || ins.op == OpCode::STORE_LOCAL) {
            out << ins.operand;
        }
        out << "\n";
    }
}

inline void disassembleProgram(const ProgramBytecode& prog, std::ostream& out) {
    for (const auto& fn : prog.functions) {
        disassembleChunk("fn " + fn.name + "/" + std::to_string(fn.arity), fn.chunk, out);
    }
    disassembleChunk("main", prog.mainChunk, out);
    out << "==================================\n";
}

// ================= COMPILER =================

class BytecodeCompiler {
public:
    explicit BytecodeCompiler(const std::string& source) : source_(source) {}

    ProgramBytecode compile(const std::vector<std::unique_ptr<Stmt>>& program) {
        ProgramBytecode out;
        fnIndex_.clear();
        fnDims_.clear();
        globalDims_.clear();

        // Первый проход: регистрируем сигнатуры функций (поддержка рекурсии)
        for (const auto& stmt : program) {
            if (const auto* fnS = dynamic_cast<const FnDeclStmt*>(stmt.get())) {
                if (fnIndex_.count(fnS->name)) {
                    throw std::runtime_error("CompileError: duplicate function '" + fnS->name + "'");
                }
                int idx = static_cast<int>(out.functions.size());
                fnIndex_[fnS->name] = idx;
                FunctionObject obj;
                obj.name = fnS->name;
                obj.arity = static_cast<int>(fnS->params.size());
                out.functions.push_back(std::move(obj));
            }
        }

        // Компилируем тела функций
        for (const auto& stmt : program) {
            if (const auto* fnS = dynamic_cast<const FnDeclStmt*>(stmt.get())) {
                int idx = fnIndex_[fnS->name];
                out.functions[idx] = compileFunction(*fnS);
            }
        }

        // Компилируем верхний уровень
        inFunction_ = false;
        currentChunk_ = Chunk{};
        localSlots_.clear();
        localDims_.clear();
        for (const auto& stmt : program) {
            if (dynamic_cast<const FnDeclStmt*>(stmt.get())) continue;
            compileStmt(*stmt);
        }
        out.mainChunk = std::move(currentChunk_);
        return out;
    }

private:
    const std::string& source_;
    bool inFunction_ = false;
    Chunk currentChunk_;
    std::unordered_map<std::string, int> fnIndex_;
    std::unordered_map<std::string, Dim> fnDims_;
    std::unordered_map<std::string, Dim> globalDims_;
    std::unordered_map<std::string, int> localSlots_;
    std::unordered_map<std::string, Dim> localDims_;

    FunctionObject compileFunction(const FnDeclStmt& fn) {
        inFunction_ = true;
        currentChunk_ = Chunk{};
        localSlots_.clear();
        localDims_.clear();

        for (size_t i = 0; i < fn.params.size(); i++) {
            localSlots_[fn.params[i]] = static_cast<int>(i);
            localDims_[fn.params[i]] = Dim{}; // scalar по умолчанию для параметров
        }

        compileStmt(*fn.body);

        // Неявный возврат 0 при отсутствии return
        emit(OpCode::CONSTANT, addConstant(0.0));
        emit(OpCode::RETURN);

        FunctionObject obj;
        obj.name = fn.name;
        obj.arity = static_cast<int>(fn.params.size());
        obj.localCount = static_cast<int>(localSlots_.size());
        obj.chunk = std::move(currentChunk_);
        return obj;
    }

    int addConstant(double value) {
        currentChunk_.constants.push_back(value);
        return static_cast<int>(currentChunk_.constants.size() - 1);
    }

    int addName(const std::string& name) {
        for (size_t i = 0; i < currentChunk_.names.size(); i++) {
            if (currentChunk_.names[i] == name) return static_cast<int>(i);
        }
        currentChunk_.names.push_back(name);
        return static_cast<int>(currentChunk_.names.size() - 1);
    }

    int emit(OpCode op, int operand = 0) {
        currentChunk_.code.push_back({op, operand});
        return static_cast<int>(currentChunk_.code.size() - 1);
    }

    void patchJump(int idx, int target) { currentChunk_.code[idx].operand = target; }

    int getOrCreateLocal(const std::string& name) {
        auto it = localSlots_.find(name);
        if (it != localSlots_.end()) return it->second;
        int slot = static_cast<int>(localSlots_.size());
        localSlots_[name] = slot;
        return slot;
    }

    void compileStmt(const Stmt& stmt) {
        if (const auto* letS = dynamic_cast<const LetStmt*>(&stmt)) {
            Dim d = compileExpr(*letS->expr);
            if (inFunction_) {
                int slot = getOrCreateLocal(letS->name);
                localDims_[letS->name] = d;
                emit(OpCode::STORE_LOCAL, slot);
            } else {
                globalDims_[letS->name] = d;
                emit(OpCode::STORE_GLOBAL, addName(letS->name));
            }
        } else if (const auto* assignS = dynamic_cast<const AssignStmt*>(&stmt)) {
            Dim d = compileExpr(*assignS->expr);
            if (inFunction_ && localSlots_.count(assignS->name)) {
                Dim prev = localDims_[assignS->name];
                if (prev != d) {
                    throw std::runtime_error(formatDiagnostic(
                        source_, "DimensionError", assignS->expr->line, assignS->expr->col, assignS->expr->length,
                        "cannot assign " + d.toString() + " to '" + assignS->name + "' (" + prev.toString() + ")"
                    ));
                }
                emit(OpCode::STORE_LOCAL, localSlots_[assignS->name]);
            } else {
                auto it = globalDims_.find(assignS->name);
                if (it != globalDims_.end() && it->second != d) {
                    throw std::runtime_error(formatDiagnostic(
                        source_, "DimensionError", assignS->expr->line, assignS->expr->col, assignS->expr->length,
                        "cannot assign " + d.toString() + " to '" + assignS->name + "' (" + it->second.toString() + ")"
                    ));
                }
                globalDims_[assignS->name] = d;
                emit(OpCode::STORE_GLOBAL, addName(assignS->name));
            }
        } else if (const auto* retS = dynamic_cast<const ReturnStmt*>(&stmt)) {
            if (retS->expr) compileExpr(*retS->expr);
            else emit(OpCode::CONSTANT, addConstant(0.0));
            emit(OpCode::RETURN);
        } else if (const auto* printS = dynamic_cast<const PrintStmt*>(&stmt)) {
            compileExpr(*printS->expr);
            emit(OpCode::PRINT);
        } else if (const auto* exprS = dynamic_cast<const ExprStmt*>(&stmt)) {
            compileExpr(*exprS->expr);
            emit(OpCode::POP);
        } else if (const auto* blockS = dynamic_cast<const BlockStmt*>(&stmt)) {
            for (const auto& s : blockS->statements) compileStmt(*s);
        } else if (const auto* ifS = dynamic_cast<const IfStmt*>(&stmt)) {
            compileExpr(*ifS->cond);
            int jumpFalse = emit(OpCode::JUMP_IF_FALSE, 0);
            compileStmt(*ifS->thenBranch);
            if (ifS->elseBranch) {
                int jumpEnd = emit(OpCode::JUMP, 0);
                patchJump(jumpFalse, static_cast<int>(currentChunk_.code.size()));
                compileStmt(*ifS->elseBranch);
                patchJump(jumpEnd, static_cast<int>(currentChunk_.code.size()));
            } else {
                patchJump(jumpFalse, static_cast<int>(currentChunk_.code.size()));
            }
        } else if (const auto* whileS = dynamic_cast<const WhileStmt*>(&stmt)) {
            int start = static_cast<int>(currentChunk_.code.size());
            compileExpr(*whileS->cond);
            int exitJump = emit(OpCode::JUMP_IF_FALSE, 0);
            compileStmt(*whileS->body);
            emit(OpCode::JUMP, start);
            patchJump(exitJump, static_cast<int>(currentChunk_.code.size()));
        }
    }

    Dim compileExpr(const Expr& expr) {
        if (const auto* num = dynamic_cast<const NumberExpr*>(&expr)) {
            emit(OpCode::CONSTANT, addConstant(num->value));
            return num->dim;
        }
        if (const auto* var = dynamic_cast<const VarExpr*>(&expr)) {
            if (inFunction_ && localSlots_.count(var->name)) {
                emit(OpCode::LOAD_LOCAL, localSlots_[var->name]);
                return localDims_[var->name];
            }
            auto it = globalDims_.find(var->name);
            if (it == globalDims_.end()) {
                throw std::runtime_error(formatDiagnostic(
                    source_, "CompileError", var->line, var->col, var->length,
                    "undefined variable '" + var->name + "'"
                ));
            }
            emit(OpCode::LOAD_GLOBAL, addName(var->name));
            return it->second;
        }
        if (const auto* un = dynamic_cast<const UnaryExpr*>(&expr)) {
            Dim d = compileExpr(*un->right);
            if (un->op == TokenType::MINUS) emit(OpCode::NEG);
            return d;
        }
        if (const auto* call = dynamic_cast<const CallExpr*>(&expr)) {
            auto it = fnIndex_.find(call->callee);
            if (it == fnIndex_.end()) {
                throw std::runtime_error(formatDiagnostic(
                    source_, "CompileError", call->line, call->col, call->length,
                    "undefined function '" + call->callee + "'"
                ));
            }
            for (const auto& arg : call->args) compileExpr(*arg);
            int fnIdx = it->second;
            emit(OpCode::CALL, fnIdx);
            return fnDims_[call->callee];
        }
        if (const auto* bin = dynamic_cast<const BinaryExpr*>(&expr)) {
            Dim lDim = compileExpr(*bin->left);
            Dim rDim = compileExpr(*bin->right);
            switch (bin->op) {
                case TokenType::PLUS:
                case TokenType::MINUS:
                    if (lDim != rDim) {
                        throw std::runtime_error(formatDiagnostic(
                            source_, "DimensionError", bin->line, bin->col, 1,
                            "cannot combine " + lDim.toString() + " and " + rDim.toString()
                        ));
                    }
                    emit(bin->op == TokenType::PLUS ? OpCode::ADD : OpCode::SUB);
                    return lDim;
                case TokenType::STAR:
                    emit(OpCode::MUL);
                    return lDim.mul(rDim);
                case TokenType::SLASH:
                    emit(OpCode::DIV);
                    return lDim.div(rDim);
                case TokenType::EQ_EQ:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in ==");
                    emit(OpCode::EQ);
                    return Dim{};
                case TokenType::BANG_EQ:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in !=");
                    emit(OpCode::NEQ);
                    return Dim{};
                case TokenType::LT:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in <");
                    emit(OpCode::LT);
                    return Dim{};
                case TokenType::LTE:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in <=");
                    emit(OpCode::LTE);
                    return Dim{};
                case TokenType::GT:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in >");
                    emit(OpCode::GT);
                    return Dim{};
                case TokenType::GTE:
                    if (lDim != rDim) throw std::runtime_error("DimensionError in >=");
                    emit(OpCode::GTE);
                    return Dim{};
                default:
                    throw std::runtime_error("CompilerError: unsupported operator");
            }
        }
        throw std::runtime_error("CompilerError: unknown expression");
    }
};

// ================= VM WITH CALL FRAMES =================

class VM {
public:
    void run(const ProgramBytecode& prog) {
        functions_ = &prog.functions;
        stack_.clear();
        globals_.clear();

        executeChunk(prog.mainChunk, 0, nullptr);
    }

private:
    struct Frame {
        std::vector<double> locals;
    };

    const std::vector<FunctionObject>* functions_ = nullptr;
    std::vector<double> stack_;
    std::unordered_map<std::string, double> globals_;

    double pop() {
        if (stack_.empty()) throw std::runtime_error("VMError: stack underflow");
        double v = stack_.back();
        stack_.pop_back();
        return v;
    }

    double executeChunk(const Chunk& chunk, int localCount, const std::vector<double>* args) {
        Frame frame;
        frame.locals.assign(static_cast<size_t>(localCount), 0.0);
        if (args) {
            for (size_t i = 0; i < args->size() && i < frame.locals.size(); i++) {
                frame.locals[i] = (*args)[i];
            }
        }

        size_t ip = 0;
        while (ip < chunk.code.size()) {
            const Instruction& ins = chunk.code[ip];
            switch (ins.op) {
                case OpCode::CONSTANT:
                    stack_.push_back(chunk.constants[ins.operand]);
                    ip++;
                    break;
                case OpCode::NEG: {
                    double v = pop();
                    stack_.push_back(-v);
                    ip++;
                    break;
                }
                case OpCode::POP:
                    pop();
                    ip++;
                    break;
                case OpCode::STORE_GLOBAL:
                    globals_[chunk.names[ins.operand]] = pop();
                    ip++;
                    break;
                case OpCode::LOAD_GLOBAL: {
                    const std::string& name = chunk.names[ins.operand];
                    auto it = globals_.find(name);
                    if (it == globals_.end()) throw std::runtime_error("VMError: undefined variable '" + name + "'");
                    stack_.push_back(it->second);
                    ip++;
                    break;
                }
                case OpCode::STORE_LOCAL:
                    frame.locals[static_cast<size_t>(ins.operand)] = pop();
                    ip++;
                    break;
                case OpCode::LOAD_LOCAL:
                    stack_.push_back(frame.locals[static_cast<size_t>(ins.operand)]);
                    ip++;
                    break;
                case OpCode::ADD: { double b = pop(), a = pop(); stack_.push_back(a + b); ip++; break; }
                case OpCode::SUB: { double b = pop(), a = pop(); stack_.push_back(a - b); ip++; break; }
                case OpCode::MUL: { double b = pop(), a = pop(); stack_.push_back(a * b); ip++; break; }
                case OpCode::DIV: {
                    double b = pop(), a = pop();
                    if (b == 0.0) throw std::runtime_error("VMError: division by zero");
                    stack_.push_back(a / b);
                    ip++;
                    break;
                }
                case OpCode::EQ:  { double b = pop(), a = pop(); stack_.push_back(a == b ? 1.0 : 0.0); ip++; break; }
                case OpCode::NEQ: { double b = pop(), a = pop(); stack_.push_back(a != b ? 1.0 : 0.0); ip++; break; }
                case OpCode::LT:  { double b = pop(), a = pop(); stack_.push_back(a < b ? 1.0 : 0.0); ip++; break; }
                case OpCode::LTE: { double b = pop(), a = pop(); stack_.push_back(a <= b ? 1.0 : 0.0); ip++; break; }
                case OpCode::GT:  { double b = pop(), a = pop(); stack_.push_back(a > b ? 1.0 : 0.0); ip++; break; }
                case OpCode::GTE: { double b = pop(), a = pop(); stack_.push_back(a >= b ? 1.0 : 0.0); ip++; break; }
                case OpCode::JUMP:
                    ip = static_cast<size_t>(ins.operand);
                    break;
                case OpCode::JUMP_IF_FALSE: {
                    double cond = pop();
                    if (cond == 0.0) ip = static_cast<size_t>(ins.operand);
                    else ip++;
                    break;
                }
                case OpCode::CALL: {
                    const FunctionObject& fn = (*functions_)[static_cast<size_t>(ins.operand)];
                    std::vector<double> argsVec(static_cast<size_t>(fn.arity), 0.0);
                    for (int i = fn.arity - 1; i >= 0; i--) {
                        argsVec[static_cast<size_t>(i)] = pop();
                    }
                    double retVal = executeChunk(fn.chunk, fn.localCount, &argsVec);
                    stack_.push_back(retVal);
                    ip++;
                    break;
                }
                case OpCode::RETURN:
                    return pop();
                case OpCode::PRINT:
                    std::cout << pop() << "\n";
                    ip++;
                    break;
            }
        }
        return 0.0;
    }
};

} // namespace aether