// ============================================================================
// Nova Compiler — Parser Implementation
// ============================================================================

#include <Nova/Parser/Parser.hpp>
#include <Nova/Utils/ErrorReporter.hpp>

namespace Nova {

// ============================================================================
// Constructor
// ============================================================================
Parser::Parser(std::vector<Token> tokens, ErrorReporter& reporter)
    : tokens_(std::move(tokens)), reporter_(reporter) {}

// ============================================================================
// parse — Entry point
// ============================================================================
// Iteratively parses statements until EOF is reached.
// If a syntax error occurs, we catch ParseError, synchronize the parser,
// and attempt to parse the next statement so multiple errors can be reported.
// ============================================================================
std::vector<std::unique_ptr<Stmt>> Parser::parse() {
    std::vector<std::unique_ptr<Stmt>> statements;

    while (!isAtEnd()) {
        try {
            std::unique_ptr<Stmt> decl = parseDeclaration();
            if (decl) {
                statements.push_back(std::move(decl));
            }
        } catch (const ParseError&) {
            // Synchronization point: recover from error and continue compiling.
            synchronize();
        }
    }

    return statements;
}

// ============================================================================
// Statement Parsing (Recursive Descent)
// ============================================================================

// parseDeclaration — Variable/Function declarations or simple statements
std::unique_ptr<Stmt> Parser::parseDeclaration() {
    if (match(TokenType::Let)) {
        return parseLetDeclaration();
    }
    if (match(TokenType::Func)) {
        return parseFuncDeclaration();
    }
    return parseStatement();
}

// parseLetDeclaration — "let" identifier "=" expression ";"
std::unique_ptr<Stmt> Parser::parseLetDeclaration() {
    SourceLocation loc = previous().location;
    Token nameToken = consume(TokenType::Identifier, "expected variable name after 'let'");
    
    consume(TokenType::Equal, "expected '=' after variable name");
    
    std::unique_ptr<Expr> initializer = parseExpression(Precedence::Lowest);
    
    consume(TokenType::Semicolon, "expected ';' after variable declaration");
    
    return std::make_unique<LetStmt>(std::move(nameToken.lexeme), std::move(initializer), loc);
}

// parseFuncDeclaration — "func" identifier "(" parameter_list? ")" block
std::unique_ptr<Stmt> Parser::parseFuncDeclaration() {
    SourceLocation loc = previous().location;
    Token nameToken = consume(TokenType::Identifier, "expected function name after 'func'");
    
    consume(TokenType::LeftParen, "expected '(' after function name");
    
    std::vector<std::string> parameters;
    if (!check(TokenType::RightParen)) {
        do {
            Token param = consume(TokenType::Identifier, "expected parameter name");
            parameters.push_back(std::move(param.lexeme));
        } while (match(TokenType::Comma));
    }
    
    consume(TokenType::RightParen, "expected ')' after function parameters");
    
    consume(TokenType::LeftBrace, "expected '{' to start function body");
    std::unique_ptr<Stmt> body = parseBlock();
    
    // cast the base Stmt down to BlockStmt safely
    auto* blockBody = dynamic_cast<BlockStmt*>(body.get());
    if (!blockBody) {
        throw error(peek(), "expected block body for function");
    }
    
    // Release from the original unique_ptr and take ownership in specialized block
    (void)body.release();
    std::unique_ptr<BlockStmt> blockOwner(blockBody);
    
    return std::make_unique<FuncStmt>(std::move(nameToken.lexeme), std::move(parameters), std::move(blockOwner), loc);
}

// parseStatement — Control flow statements or fallback to expressions
std::unique_ptr<Stmt> Parser::parseStatement() {
    if (match(TokenType::LeftBrace)) {
        return parseBlock();
    }
    if (match(TokenType::If)) {
        return parseIfStatement();
    }
    if (match(TokenType::While)) {
        return parseWhileStatement();
    }
    if (match(TokenType::For)) {
        return parseForStatement();
    }
    if (match(TokenType::Return)) {
        return parseReturnStatement();
    }
    if (match(TokenType::Print)) {
        return parsePrintStatement();
    }
    return parseExpressionStatement();
}

// parseBlock — "{" statements* "}"
std::unique_ptr<Stmt> Parser::parseBlock() {
    SourceLocation loc = previous().location;
    std::vector<std::unique_ptr<Stmt>> statements;
    
    while (!check(TokenType::RightBrace) && !isAtEnd()) {
        std::unique_ptr<Stmt> decl = parseDeclaration();
        if (decl) {
            statements.push_back(std::move(decl));
        }
    }
    
    consume(TokenType::RightBrace, "expected '}' to close block");
    return std::make_unique<BlockStmt>(std::move(statements), loc);
}

// parseIfStatement — "if" "(" condition ")" statement ("else" statement)?
std::unique_ptr<Stmt> Parser::parseIfStatement() {
    SourceLocation loc = previous().location;
    consume(TokenType::LeftParen, "expected '(' after 'if'");
    std::unique_ptr<Expr> condition = parseExpression(Precedence::Lowest);
    consume(TokenType::RightParen, "expected ')' after 'if' condition");
    
    std::unique_ptr<Stmt> thenBranch = parseStatement();
    std::unique_ptr<Stmt> elseBranch = nullptr;
    
    if (match(TokenType::Else)) {
        elseBranch = parseStatement();
    }
    
    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch), std::move(elseBranch), loc);
}

// parseWhileStatement — "while" "(" condition ")" statement
std::unique_ptr<Stmt> Parser::parseWhileStatement() {
    SourceLocation loc = previous().location;
    consume(TokenType::LeftParen, "expected '(' after 'while'");
    std::unique_ptr<Expr> condition = parseExpression(Precedence::Lowest);
    consume(TokenType::RightParen, "expected ')' after 'while' condition");
    
    std::unique_ptr<Stmt> body = parseStatement();
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body), loc);
}

// parseForStatement — "for" "(" initializer? ";" condition? ";" increment? ")" statement
std::unique_ptr<Stmt> Parser::parseForStatement() {
    SourceLocation loc = previous().location;
    consume(TokenType::LeftParen, "expected '(' after 'for'");
    
    std::unique_ptr<Stmt> initializer = nullptr;
    if (match(TokenType::Semicolon)) {
        // empty initializer
    } else if (match(TokenType::Let)) {
        initializer = parseLetDeclaration();
    } else {
        initializer = parseExpressionStatement();
    }
    
    std::unique_ptr<Expr> condition = nullptr;
    if (!check(TokenType::Semicolon)) {
        condition = parseExpression(Precedence::Lowest);
    }
    consume(TokenType::Semicolon, "expected ';' after loop condition");
    
    std::unique_ptr<Expr> increment = nullptr;
    if (!check(TokenType::RightParen)) {
        increment = parseExpression(Precedence::Lowest);
    }
    consume(TokenType::RightParen, "expected ')' after for clauses");
    
    std::unique_ptr<Stmt> body = parseStatement();
    
    return std::make_unique<ForStmt>(std::move(initializer), std::move(condition), std::move(increment), std::move(body), loc);
}

// parseReturnStatement — "return" expression? ";"
std::unique_ptr<Stmt> Parser::parseReturnStatement() {
    SourceLocation loc = previous().location;
    std::unique_ptr<Expr> value = nullptr;
    
    if (!check(TokenType::Semicolon)) {
        value = parseExpression(Precedence::Lowest);
    }
    consume(TokenType::Semicolon, "expected ';' after return statement");
    
    return std::make_unique<ReturnStmt>(std::move(value), loc);
}

// parsePrintStatement — "print" "(" expression ")" ";"
std::unique_ptr<Stmt> Parser::parsePrintStatement() {
    SourceLocation loc = previous().location;
    consume(TokenType::LeftParen, "expected '(' after 'print'");
    std::unique_ptr<Expr> value = parseExpression(Precedence::Lowest);
    consume(TokenType::RightParen, "expected ')' after print argument");
    consume(TokenType::Semicolon, "expected ';' after print statement");
    
    return std::make_unique<PrintStmt>(std::move(value), loc);
}

// parseExpressionStatement — expression ";"
std::unique_ptr<Stmt> Parser::parseExpressionStatement() {
    SourceLocation loc = peek().location;
    std::unique_ptr<Expr> expr = parseExpression(Precedence::Lowest);
    consume(TokenType::Semicolon, "expected ';' after expression");
    return std::make_unique<ExpressionStmt>(std::move(expr), loc);
}

// ============================================================================
// Pratt Expression Parsing
// ============================================================================

// parseExpression — The core Pratt loop
std::unique_ptr<Expr> Parser::parseExpression(Precedence precedence) {
    // 1. Parse prefix operand (e.g. Variable, Number, Grouped Expr, Unary Operator)
    std::unique_ptr<Expr> left = parsePrefixFn();
    if (!left) {
        return nullptr;
    }

    // 2. While next token's precedence binds tighter than current precedence,
    //    treat the operator as infix and combine left with it.
    while (precedence < peekPrecedence()) {
        left = parseInfixFn(std::move(left));
    }

    return left;
}

// parsePrefixFn — Routes prefix token types to their parser functions
std::unique_ptr<Expr> Parser::parsePrefixFn() {
    TokenType type = peek().type;
    switch (type) {
        case TokenType::Identifier:
            return parseIdentifier();
            
        case TokenType::IntegerLiteral:
        case TokenType::FloatLiteral:
        case TokenType::StringLiteral:
        case TokenType::CharLiteral:
        case TokenType::BooleanLiteral:
            return parseLiteral();
            
        case TokenType::Minus:
        case TokenType::Bang:
            return parsePrefixExpr();
            
        case TokenType::LeftParen:
            return parseGroupedExpr();
            
        case TokenType::LeftBracket:
            return parseArrayLiteral();
            
        default:
            throw error(peek(), "expected expression");
    }
}

// parseInfixFn — Handles infix operators and routes to appropriate methods
std::unique_ptr<Expr> Parser::parseInfixFn(std::unique_ptr<Expr> left) {
    TokenType type = peek().type;
    switch (type) {
        case TokenType::Plus:
        case TokenType::Minus:
        case TokenType::Star:
        case TokenType::Slash:
        case TokenType::Percent:
        case TokenType::EqualEqual:
        case TokenType::BangEqual:
        case TokenType::Less:
        case TokenType::Greater:
        case TokenType::LessEqual:
        case TokenType::GreaterEqual:
        case TokenType::AmpAmp:
        case TokenType::PipePipe:
            return parseBinaryExpr(std::move(left));
            
        case TokenType::Equal:
            return parseAssignmentExpr(std::move(left));
            
        case TokenType::LeftParen:
            return parseCallExpr(std::move(left));
            
        case TokenType::LeftBracket:
            return parseIndexExpr(std::move(left));
            
        default:
            return left;
    }
}

// parseIdentifier — variable read
std::unique_ptr<Expr> Parser::parseIdentifier() {
    Token token = advance();
    return std::make_unique<VariableExpr>(std::move(token.lexeme), token.location);
}

// parseLiteral — literal leaf node
std::unique_ptr<Expr> Parser::parseLiteral() {
    Token token = advance();
    LiteralExpr::ValueType val;

    switch (token.type) {
        case TokenType::IntegerLiteral:
            val = std::stoi(token.lexeme);
            break;
        case TokenType::FloatLiteral:
            val = std::stod(token.lexeme);
            break;
        case TokenType::StringLiteral:
            // Strip the double quotes from string value
            val = token.lexeme.substr(1, token.lexeme.length() - 2);
            break;
        case TokenType::CharLiteral:
            // Handle character escape sequences if present
            if (token.lexeme.length() == 4 && token.lexeme[1] == '\\') {
                char escaped = token.lexeme[2];
                if (escaped == 'n') val = '\n';
                else if (escaped == 't') val = '\t';
                else if (escaped == 'r') val = '\r';
                else if (escaped == '0') val = '\0';
                else if (escaped == '\\') val = '\\';
                else if (escaped == '\'') val = '\'';
                else val = escaped;
            } else {
                val = token.lexeme[1];
            }
            break;
        case TokenType::BooleanLiteral:
            val = (token.lexeme == "true");
            break;
        default:
            throw error(token, "invalid literal type");
    }

    return std::make_unique<LiteralExpr>(val, token.location);
}

// parsePrefixExpr — unary operations: "-" expr, "!" expr
std::unique_ptr<Expr> Parser::parsePrefixExpr() {
    Token opToken = advance();
    std::unique_ptr<Expr> right = parseExpression(Precedence::Prefix);
    return std::make_unique<UnaryExpr>(std::move(opToken.lexeme), std::move(right), opToken.location);
}

// parseGroupedExpr — parenthesized expressions: "(" expr ")"
std::unique_ptr<Expr> Parser::parseGroupedExpr() {
    advance(); // consume '('
    std::unique_ptr<Expr> expr = parseExpression(Precedence::Lowest);
    consume(TokenType::RightParen, "expected ')' after expression");
    return expr;
}

// parseArrayLiteral — array definitions: "[" element* "]"
std::unique_ptr<Expr> Parser::parseArrayLiteral() {
    SourceLocation loc = peek().location;
    advance(); // consume '['

    std::vector<std::unique_ptr<Expr>> elements;
    if (!check(TokenType::RightBracket)) {
        do {
            elements.push_back(parseExpression(Precedence::Lowest));
        } while (match(TokenType::Comma));
    }

    consume(TokenType::RightBracket, "expected ']' after array elements");
    return std::make_unique<ArrayExpr>(std::move(elements), loc);
}

// parseBinaryExpr — binary operations: left op right
std::unique_ptr<Expr> Parser::parseBinaryExpr(std::unique_ptr<Expr> left) {
    Token opToken = advance();
    Precedence precedence = getPrecedence(opToken.type);
    
    // Recurse using operator's precedence limit.
    std::unique_ptr<Expr> right = parseExpression(precedence);
    return std::make_unique<BinaryExpr>(std::move(opToken.lexeme), std::move(left), std::move(right), opToken.location);
}

// parseAssignmentExpr — assignments: variable = value
std::unique_ptr<Expr> Parser::parseAssignmentExpr(std::unique_ptr<Expr> left) {
    Token opToken = advance(); // consume '='

    // Verify left hand side is a valid assignable L-value (like VariableExpr or IndexExpr)
    auto* varExpr = dynamic_cast<VariableExpr*>(left.get());
    if (!varExpr) {
        throw error(opToken, "invalid assignment target");
    }

    std::unique_ptr<Expr> value = parseExpression(Precedence::Lowest);
    return std::make_unique<AssignmentExpr>(varExpr->getName(), std::move(value), opToken.location);
}

// parseCallExpr — function call: callee(arguments)
std::unique_ptr<Expr> Parser::parseCallExpr(std::unique_ptr<Expr> left) {
    Token opToken = advance(); // consume '('
    std::vector<std::unique_ptr<Expr>> arguments;

    if (!check(TokenType::RightParen)) {
        do {
            arguments.push_back(parseExpression(Precedence::Lowest));
        } while (match(TokenType::Comma));
    }

    consume(TokenType::RightParen, "expected ')' after call arguments");
    return std::make_unique<CallExpr>(std::move(left), std::move(arguments), opToken.location);
}

// parseIndexExpr — array indices: array[index]
std::unique_ptr<Expr> Parser::parseIndexExpr(std::unique_ptr<Expr> left) {
    Token opToken = advance(); // consume '['
    std::unique_ptr<Expr> index = parseExpression(Precedence::Lowest);
    consume(TokenType::RightBracket, "expected ']' after index expression");
    return std::make_unique<IndexExpr>(std::move(left), std::move(index), opToken.location);
}

// ============================================================================
// Precedence Mappings
// ============================================================================

Precedence Parser::getPrecedence(TokenType type) const noexcept {
    switch (type) {
        case TokenType::Equal:
            return Precedence::Assignment;
        case TokenType::AmpAmp:
        case TokenType::PipePipe:
            return Precedence::Logical;
        case TokenType::EqualEqual:
        case TokenType::BangEqual:
        case TokenType::Less:
        case TokenType::Greater:
        case TokenType::LessEqual:
        case TokenType::GreaterEqual:
            return Precedence::Comparison;
        case TokenType::Plus:
        case TokenType::Minus:
            return Precedence::Sum;
        case TokenType::Star:
        case TokenType::Slash:
        case TokenType::Percent:
            return Precedence::Product;
        case TokenType::LeftParen:
            return Precedence::Call;
        case TokenType::LeftBracket:
            return Precedence::Index;
        default:
            return Precedence::Lowest;
    }
}

Precedence Parser::peekPrecedence() const noexcept {
    return getPrecedence(peek().type);
}

// ============================================================================
// Token Utilities
// ============================================================================

const Token& Parser::peek() const noexcept {
    return tokens_[current_];
}

const Token& Parser::peekNext() const noexcept {
    if (isAtEnd()) return tokens_[current_];
    return tokens_[current_ + 1];
}

const Token& Parser::previous() const noexcept {
    return tokens_[current_ - 1];
}

bool Parser::isAtEnd() const noexcept {
    return peek().type == TokenType::Eof;
}

const Token& Parser::advance() noexcept {
    if (!isAtEnd()) current_++;
    return previous();
}

bool Parser::check(TokenType type) const noexcept {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(TokenType type) noexcept {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    throw error(peek(), message);
}

// ============================================================================
// Error Recovery (Synchronization)
// ============================================================================
// Skips tokens until we reach the start of a new statement.
// This is called when a ParseError is caught, reset the state to a clean boundaries.
// ============================================================================
void Parser::synchronize() noexcept {
    advance(); // Consume the offending token.

    while (!isAtEnd()) {
        // If we hit a semicolon, the statement is done, so the next token is the start of a statement.
        if (previous().type == TokenType::Semicolon) return;

        // Keywords starting declarations or structures mark statement boundaries.
        switch (peek().type) {
            case TokenType::Let:
            case TokenType::Func:
            case TokenType::If:
            case TokenType::While:
            case TokenType::For:
            case TokenType::Return:
            case TokenType::Print:
                return;
            default:
                break;
        }

        advance();
    }
}

Parser::ParseError Parser::error(const Token& token, const std::string& message) {
    reporter_.reportError(token.location, message, token.lexeme.length());
    return ParseError();
}

} // namespace Nova
