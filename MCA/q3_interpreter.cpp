#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <variant>
#include <optional>
#include <functional>
#include <fstream>
#include <sstream>
#include <cctype>

// =============================================================================
// MCA Level Problem: Interpreter for a Simple Programming Language
// Problem: Implement a lexer, parser, and interpreter for a mini-language
// =============================================================================

// ---------- Lexer ----------
enum class TokenType {
    NUMBER, IDENTIFIER, STRING,
    PLUS, MINUS, MUL, DIV, MOD,
    ASSIGN, EQ, NEQ, LT, GT, LTE, GTE,
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    COMMA, SEMICOLON, COLON,
    IF, ELSE, WHILE, FOR, FUNC, RETURN, PRINT, LET, CONST,
    END_OF_FILE, UNKNOWN
};

struct Token {
    TokenType type;
    std::string value;
    size_t line, column;
    
    Token(TokenType t, std::string v, size_t l, size_t c) 
        : type(t), value(std::move(v)), line(l), column(c) {}
};

class Lexer {
    std::string input;
    size_t pos = 0, line = 1, column = 1;
    std::unordered_map<std::string, TokenType> keywords = {
        {"if", TokenType::IF}, {"else", TokenType::ELSE}, {"while", TokenType::WHILE},
        {"for", TokenType::FOR}, {"func", TokenType::FUNC}, {"return", TokenType::RETURN},
        {"print", TokenType::PRINT}, {"let", TokenType::LET}, {"const", TokenType::CONST}
    };
    
    char peek() const { return pos < input.size() ? input[pos] : '\0'; }
    char get() { 
        char c = peek(); 
        if (c == '\n') { line++; column = 1; } else column++;
        pos++; return c; 
    }
    void skipWhitespace() { while (std::isspace(peek())) get(); }
    
public:
    explicit Lexer(std::string src) : input(std::move(src)) {}
    
    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos < input.size()) {
            skipWhitespace();
            if (pos >= input.size()) break;
            
            size_t startLine = line, startCol = column;
            char c = get();
            
            if (std::isdigit(c)) {
                std::string num(1, c);
                while (std::isdigit(peek()) || peek() == '.') num += get();
                tokens.emplace_back(TokenType::NUMBER, num, startLine, startCol);
            }
            else if (std::isalpha(c) || c == '_') {
                std::string id(1, c);
                while (std::isalnum(peek()) || peek() == '_') id += get();
                auto it = keywords.find(id);
                tokens.emplace_back(it != keywords.end() ? it->second : TokenType::IDENTIFIER, 
                                  id, startLine, startCol);
            }
            else if (c == '"') {
                std::string str;
                while (peek() != '"' && peek() != '\0') str += get();
                get(); // consume closing quote
                tokens.emplace_back(TokenType::STRING, str, startLine, startCol);
            }
            else {
                TokenType type = TokenType::UNKNOWN;
                std::string val(1, c);
                switch (c) {
                    case '+': type = TokenType::PLUS; break;
                    case '-': 
                        if (peek() == '>') { val += get(); type = TokenType::UNKNOWN; } // =>
                        else type = TokenType::MINUS; break;
                    case '*': type = TokenType::MUL; break;
                    case '/': type = TokenType::DIV; break;
                    case '%': type = TokenType::MOD; break;
                    case '=': 
                        if (peek() == '=') { val += get(); type = TokenType::EQ; }
                        else type = TokenType::ASSIGN; break;
                    case '!': 
                        if (peek() == '=') { val += get(); type = TokenType::NEQ; } break;
                    case '<': 
                        if (peek() == '=') { val += get(); type = TokenType::LTE; }
                        else type = TokenType::LT; break;
                    case '>': 
                        if (peek() == '=') { val += get(); type = TokenType::GTE; }
                        else type = TokenType::GT; break;
                    case '(': type = TokenType::LPAREN; break;
                    case ')': type = TokenType::RPAREN; break;
                    case '{': type = TokenType::LBRACE; break;
                    case '}': type = TokenType::RBRACE; break;
                    case '[': type = TokenType::LBRACKET; break;
                    case ']': type = TokenType::RBRACKET; break;
                    case ',': type = TokenType::COMMA; break;
                    case ';': type = TokenType::SEMICOLON; break;
                    case ':': type = TokenType::COLON; break;
                }
                tokens.emplace_back(type, val, startLine, startCol);
            }
        }
        tokens.emplace_back(TokenType::END_OF_FILE, "", line, column);
        return tokens;
    }
};

// ---------- AST Nodes ----------
struct Expr; using ExprPtr = std::shared_ptr<Expr>;
struct Stmt; using StmtPtr = std::shared_ptr<Stmt>;

struct Expr {
    virtual ~Expr() = default;
    virtual std::string toString() const = 0;
};

struct NumberExpr : Expr {
    double value;
    NumberExpr(double v) : value(v) {}
    std::string toString() const override { return std::to_string(value); }
};

struct StringExpr : Expr {
    std::string value;
    StringExpr(std::string v) : value(std::move(v)) {}
    std::string toString() const override { return "\"" + value + "\""; }
};

struct VariableExpr : Expr {
    std::string name;
    VariableExpr(std::string n) : name(std::move(n)) {}
    std::string toString() const override { return name; }
};

struct BinaryExpr : Expr {
    ExprPtr left, right;
    TokenType op;
    BinaryExpr(ExprPtr l, TokenType o, ExprPtr r) : left(l), right(r), op(o) {}
    std::string toString() const override { 
        return "(" + left->toString() + " " + tokenToStr(op) + " " + right->toString() + ")"; 
    }
private:
    static std::string tokenToStr(TokenType t) {
        switch(t) { case TokenType::PLUS: return "+"; case TokenType::MINUS: return "-"; 
        case TokenType::MUL: return "*"; case TokenType::DIV: return "/"; 
        case TokenType::EQ: return "=="; case TokenType::NEQ: return "!=";
        case TokenType::LT: return "<"; case TokenType::GT: return ">";
        case TokenType::LTE: return "<="; case TokenType::GTE: return ">="; default: return "?"; }
    }
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
    CallExpr(std::string c, std::vector<ExprPtr> a) : callee(std::move(c)), args(std::move(a)) {}
    std::string toString() const override {
        std::string s = callee + "(";
        for (size_t i = 0; i < args.size(); ++i) {
            if (i) s += ", ";
            s += args[i]->toString();
        }
        return s + ")";
    }
};

struct Stmt {
    virtual ~Stmt() = default;
    virtual std::string toString() const = 0;
};

struct ExpressionStmt : Stmt {
    ExprPtr expr;
    ExpressionStmt(ExprPtr e) : expr(std::move(e)) {}
    std::string toString() const override { return expr->toString() + ";"; }
};

struct PrintStmt : Stmt {
    ExprPtr expr;
    PrintStmt(ExprPtr e) : expr(std::move(e)) {}
    std::string toString() const override { return "print " + expr->toString() + ";"; }
};

struct LetStmt : Stmt {
    std::string name;
    ExprPtr initializer;
    bool isConst;
    LetStmt(bool c, std::string n, ExprPtr i) : name(std::move(n)), initializer(std::move(i)), isConst(c) {}
    std::string toString() const override { return (isConst ? "const " : "let ") + name + " = " + initializer->toString() + ";"; }
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    BlockStmt(std::vector<StmtPtr> s) : statements(std::move(s)) {}
    std::string toString() const override {
        std::string s = "{";
        for (auto& stmt : statements) s += "\n  " + stmt->toString();
        return s + "\n}";
    }
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch, elseBranch;
    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e) : condition(std::move(c)), thenBranch(std::move(t)), elseBranch(std::move(e)) {}
    std::string toString() const override { 
        return "if " + condition->toString() + " " + thenBranch->toString() + 
               (elseBranch ? " else " + elseBranch->toString() : ""); 
    }
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    WhileStmt(ExprPtr c, StmtPtr b) : condition(std::move(c)), body(std::move(b)) {}
    std::string toString() const override { return "while " + condition->toString() + " " + body->toString(); }
};

struct ReturnStmt : Stmt {
    ExprPtr value;
    ReturnStmt(ExprPtr v) : value(std::move(v)) {}
    std::string toString() const override { return "return " + value->toString() + ";"; }
};

struct FuncStmt : Stmt {
    std::string name;
    std::vector<std::string> params;
    StmtPtr body;
    FuncStmt(std::string n, std::vector<std::string> p, StmtPtr b) : name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
    std::string toString() const override {
        std::string s = "func " + name + "(";
        for (size_t i = 0; i < params.size(); ++i) {
            if (i) s += ", ";
            s += params[i];
        }
        return s + ") " + body->toString();
    }
};

// ---------- Parser ----------
class Parser {
    std::vector<Token> tokens;
    size_t current = 0;
    
    const Token& peek() const { return tokens[current]; }
    const Token& previous() const { return tokens[current - 1]; }
    bool check(TokenType type) const { return peek().type == type; }
    bool match(std::initializer_list<TokenType> types) {
        for (auto t : types) if (check(t)) { advance(); return true; }
        return false;
    }
    Token advance() { if (!check(TokenType::END_OF_FILE)) current++; return previous(); }
    
    ExprPtr parseExpression(int minPrec = 0);
    ExprPtr parsePrimary();
    StmtPtr parseStatement();
    StmtPtr parseBlock();
    
public:
    explicit Parser(std::vector<Token> t) : tokens(std::move(t)) {}
    
    std::vector<StmtPtr> parse() {
        std::vector<StmtPtr> statements;
        while (!check(TokenType::END_OF_FILE)) {
            statements.push_back(parseStatement());
        }
        return statements;
    }
};

ExprPtr Parser::parsePrimary() {
    if (match({TokenType::NUMBER})) {
        return std::make_shared<NumberExpr>(std::stod(previous().value));
    }
    if (match({TokenType::STRING})) {
        return std::make_shared<StringExpr>(previous().value);
    }
    if (match({TokenType::IDENTIFIER})) {
        std::string name = previous().value;
        if (match({TokenType::LPAREN})) {
            std::vector<ExprPtr> args;
            if (!check(TokenType::RPAREN)) {
                do { args.push_back(parseExpression()); } while (match({TokenType::COMMA}));
            }
            if (!match({TokenType::RPAREN})) throw std::runtime_error("Expected ')'");
            return std::make_shared<CallExpr>(name, std::move(args));
        }
        return std::make_shared<VariableExpr>(name);
    }
    if (match({TokenType::LPAREN})) {
        ExprPtr expr = parseExpression();
        if (!match({TokenType::RPAREN})) throw std::runtime_error("Expected ')'");
        return expr;
    }
    throw std::runtime_error("Unexpected token: " + peek().value);
}

int getPrecedence(TokenType op) {
    switch(op) {
        case TokenType::EQ: case TokenType::NEQ: case TokenType::LT: 
        case TokenType::GT: case TokenType::LTE: case TokenType::GTE: return 1;
        case TokenType::PLUS: case TokenType::MINUS: return 2;
        case TokenType::MUL: case TokenType::DIV: case TokenType::MOD: return 3;
        default: return 0;
    }
}

ExprPtr Parser::parseExpression(int minPrec) {
    ExprPtr left = parsePrimary();
    
    while (true) {
        TokenType op = peek().type;
        int prec = getPrecedence(op);
        if (prec < minPrec) break;
        
        advance();
        ExprPtr right = parseExpression(prec + 1);
        left = std::make_shared<BinaryExpr>(left, op, right);
    }
    return left;
}

StmtPtr Parser::parseStatement() {
    if (match({TokenType::PRINT})) {
        ExprPtr expr = parseExpression();
        if (!match({TokenType::SEMICOLON})) throw std::runtime_error("Expected ';'");
        return std::make_shared<PrintStmt>(expr);
    }
    if (match({TokenType::LET, TokenType::CONST})) {
        bool isConst = previous().type == TokenType::CONST;
        if (!match({TokenType::IDENTIFIER})) throw std::runtime_error("Expected identifier");
        std::string name = previous().value;
        if (!match({TokenType::ASSIGN})) throw std::runtime_error("Expected '='");
        ExprPtr init = parseExpression();
        if (!match({TokenType::SEMICOLON})) throw std::runtime_error("Expected ';'");
        return std::make_shared<LetStmt>(isConst, name, init);
    }
    if (match({TokenType::IF})) {
        if (!match({TokenType::LPAREN})) throw std::runtime_error("Expected '('");
        ExprPtr cond = parseExpression();
        if (!match({TokenType::RPAREN})) throw std::runtime_error("Expected ')'");
        StmtPtr thenBr = parseStatement();
        StmtPtr elseBr = nullptr;
        if (match({TokenType::ELSE})) elseBr = parseStatement();
        return std::make_shared<IfStmt>(cond, thenBr, elseBr);
    }
    if (match({TokenType::WHILE})) {
        if (!match({TokenType::LPAREN})) throw std::runtime_error("Expected '('");
        ExprPtr cond = parseExpression();
        if (!match({TokenType::RPAREN})) throw std::runtime_error("Expected ')'");
        StmtPtr body = parseStatement();
        return std::make_shared<WhileStmt>(cond, body);
    }
    if (match({TokenType::FUNC})) {
        if (!match({TokenType::IDENTIFIER})) throw std::runtime_error("Expected function name");
        std::string name = previous().value;
        if (!match({TokenType::LPAREN})) throw std::runtime_error("Expected '('");
        std::vector<std::string> params;
        if (!check(TokenType::RPAREN)) {
            do { 
                if (!match({TokenType::IDENTIFIER})) throw std::runtime_error("Expected parameter name");
                params.push_back(previous().value);
            } while (match({TokenType::COMMA}));
        }
        if (!match({TokenType::RPAREN})) throw std::runtime_error("Expected ')'");
        StmtPtr body = parseStatement();
        return std::make_shared<FuncStmt>(name, std::move(params), body);
    }
    if (match({TokenType::RETURN})) {
        ExprPtr val = parseExpression();
        if (!match({TokenType::SEMICOLON})) throw std::runtime_error("Expected ';'");
        return std::make_shared<ReturnStmt>(val);
    }
    if (match({TokenType::LBRACE})) {
        return parseBlock();
    }
    
    ExprPtr expr = parseExpression();
    if (!match({TokenType::SEMICOLON})) throw std::runtime_error("Expected ';'");
    return std::make_shared<ExpressionStmt>(expr);
}

StmtPtr Parser::parseBlock() {
    std::vector<StmtPtr> stmts;
    while (!check(TokenType::RBRACE) && !check(TokenType::END_OF_FILE)) {
        stmts.push_back(parseStatement());
    }
    if (!match({TokenType::RBRACE})) throw std::runtime_error("Expected '}'");
    return std::make_shared<BlockStmt>(std::move(stmts));
}

// ---------- Interpreter ----------
using Value = std::variant<double, std::string, std::monostate>;

class Environment {
    std::unordered_map<std::string, Value> values;
    std::shared_ptr<Environment> enclosing;
    
public:
    Environment(std::shared_ptr<Environment> enc = nullptr) : enclosing(enc) {}
    
    void define(const std::string& name, Value value) { values[name] = value; }
    void assign(const std::string& name, Value value) {
        if (values.count(name)) { values[name] = value; return; }
        if (enclosing) enclosing->assign(name, value);
        else throw std::runtime_error("Undefined variable: " + name);
    }
    Value get(const std::string& name) const {
        auto it = values.find(name);
        if (it != values.end()) return it->second;
        if (enclosing) return enclosing->get(name);
        throw std::runtime_error("Undefined variable: " + name);
    }
    std::shared_ptr<Environment> createChild() { return std::make_shared<Environment>(shared_from_this()); }
};

class Interpreter {
    std::shared_ptr<Environment> globals = std::make_shared<Environment>();
    std::shared_ptr<Environment> current = globals;
    std::unordered_map<std::string, std::pair<std::vector<std::string>, StmtPtr>> functions;
    
    Value evaluate(ExprPtr expr) {
        if (auto num = std::dynamic_pointer_cast<NumberExpr>(expr)) return num->value;
        if (auto str = std::dynamic_pointer_cast<StringExpr>(expr)) return str->value;
        if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) return current->get(var->name);
        if (auto bin = std::dynamic_pointer_cast<BinaryExpr>(expr)) {
            Value l = evaluate(bin->left), r = evaluate(bin->right);
            if (std::holds_alternative<double>(l) && std::holds_alternative<double>(r)) {
                double lv = std::get<double>(l), rv = std::get<double>(r);
                switch(bin->op) {
                    case TokenType::PLUS: return lv + rv;
                    case TokenType::MINUS: return lv - rv;
                    case TokenType::MUL: return lv * rv;
                    case TokenType::DIV: return rv != 0 ? lv / rv : throw std::runtime_error("Division by zero");
                    case TokenType::EQ: return lv == rv;
                    case TokenType::NEQ: return lv != rv;
                    case TokenType::LT: return lv < rv;
                    case TokenType::GT: return lv > rv;
                    case TokenType::LTE: return lv <= rv;
                    case TokenType::GTE: return lv >= rv;
                    default: break;
                }
            }
            throw std::runtime_error("Invalid binary operation");
        }
        if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
            if (call->callee == "print") {
                for (auto& arg : call->args) {
                    Value v = evaluate(arg);
                    if (std::holds_alternative<double>(v)) std::cout << std::get<double>(v);
                    else if (std::holds_alternative<std::string>(v)) std::cout << std::get<std::string>(v);
                }
                std::cout << "\n";
                return std::monostate{};
            }
            auto it = functions.find(call->callee);
            if (it == functions.end()) throw std::runtime_error("Unknown function: " + call->callee);
            
            auto& [params, body] = it->second;
            if (params.size() != call->args.size()) throw std::runtime_error("Argument count mismatch");
            
            auto prevEnv = current;
            current = current->createChild();
            for (size_t i = 0; i < params.size(); ++i) {
                current->define(params[i], evaluate(call->args[i]));
            }
            try { execute(body); } 
            catch (const Value& ret) { current = prevEnv; return ret; }
            current = prevEnv;
            return std::monostate{};
        }
        return std::monostate{};
    }
    
    void execute(StmtPtr stmt) {
        if (auto es = std::dynamic_pointer_cast<ExpressionStmt>(stmt)) { evaluate(es->expr); return; }
        if (auto ps = std::dynamic_pointer_cast<PrintStmt>(stmt)) { evaluate(ps->expr); return; }
        if (auto ls = std::dynamic_pointer_cast<LetStmt>(stmt)) {
            current->define(ls->name, evaluate(ls->initializer)); return;
        }
        if (auto bs = std::dynamic_pointer_cast<BlockStmt>(stmt)) {
            auto prev = current;
            current = current->createChild();
            for (auto& s : bs->statements) execute(s);
            current = prev; return;
        }
        if (auto is = std::dynamic_pointer_cast<IfStmt>(stmt)) {
            Value cond = evaluate(is->condition);
            bool truthy = std::holds_alternative<double>(cond) ? std::get<double>(cond) != 0 : true;
            if (truthy) execute(is->thenBranch);
            else if (is->elseBranch) execute(is->elseBranch);
            return;
        }
        if (auto ws = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
            while (true) {
                Value cond = evaluate(ws->condition);
                bool truthy = std::holds_alternative<double>(cond) ? std::get<double>(cond) != 0 : true;
                if (!truthy) break;
                execute(ws->body);
            }
            return;
        }
        if (auto fs = std::dynamic_pointer_cast<FuncStmt>(stmt)) {
            functions[fs->name] = {fs->params, fs->body}; return;
        }
        if (auto rs = std::dynamic_pointer_cast<ReturnStmt>(stmt)) {
            throw evaluate(rs->value); // Use exception for return
        }
    }
    
public:
    void interpret(const std::vector<StmtPtr>& statements) {
        for (auto& stmt : statements) execute(stmt);
    }
};

// ---------- Main ----------
int main() {
    std::cout << "=== MCA Level: Mini Language Interpreter ===\n\n";
    
    std::string code = R"(
        func factorial(n) {
            if (n <= 1) return 1;
            return n * factorial(n - 1);
        }
        
        let result = factorial(5);
        print "Factorial of 5: ";
        print result;
        
        let sum = 0;
        for (let i = 1; i <= 10; i = i + 1) {
            sum = sum + i;
        }
        print "Sum 1 to 10: ";
        print sum;
    )";
    
    // Note: The parser doesn't support 'for' loops yet, so let's use while instead
    code = R"(
        func factorial(n) {
            if (n <= 1) return 1;
            return n * factorial(n - 1);
        }
        
        let result = factorial(5);
        print "Factorial of 5: ";
        print result;
        
        let sum = 0;
        let i = 1;
        while (i <= 10) {
            sum = sum + i;
            i = i + 1;
        }
        print "Sum 1 to 10: ";
        print sum;
    )";
    
    try {
        Lexer lexer(code);
        auto tokens = lexer.tokenize();
        
        Parser parser(std::move(tokens));
        auto ast = parser.parse();
        
        std::cout << "--- AST ---\n";
        for (auto& stmt : ast) std::cout << stmt->toString() << "\n";
        
        std::cout << "\n--- Execution ---\n";
        Interpreter interpreter;
        interpreter.interpret(ast);
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
    
    std::cout << "\n=== Demo Complete ===\n";
    return 0;
}