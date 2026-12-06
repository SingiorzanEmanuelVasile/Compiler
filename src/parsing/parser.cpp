#include "parser.h"
#include "ast_arena.h"
#include "token.h"
#include "source_manager.h"

#include <cstddef>
#include <vector>
#include <stdexcept>
#include <string_view>
#include <charconv>
#include <utility>

namespace compiler {

    const Token& Parser::advance() {
        const Token& consumed = tokens_[current_];

        if (tokens_[current_].kind != TokenKind::EndOfFile) {
            current_++;
        }

        return consumed;
    }

    bool Parser::check(TokenKind kind) const {
        if (tokens_[current_].kind == kind) {
            return true;
        }

        return false;
    }

    bool Parser::match(TokenKind kind) {
        if (!check(kind)) {
            return false;
        }

        advance();
        return true;
    }

    const Token& Parser::expect(TokenKind kind) {
        if (!check(kind)) {
            throw std::runtime_error("unexpected token");
        }

        return advance();
    }

    Expr* Parser::parseIntegerLiteralExpr() {
        const Token& token = advance();
        std::string_view text = sourceManager_.getText(token.span);
        std::int64_t value = 0;

        for (char c : text) {
            int digit = c - '0';

            if (value > (INT64_MAX - digit) / 10) {
                throw std::runtime_error("integer literal out of range");
            }

            value = value * 10 + digit;
        }

        return arena_.make<IntegerLiteralExpr>(token.span, value);
    }

    Expr* Parser::parseBoolLiteralExpr() {
        const Token& token = advance();

        bool value = token.kind == TokenKind::True;

        return arena_.make<BoolLiteralExpr>(token.span, value);
    }

    Expr* Parser::parseNameExpr() {
        const Token& token = advance();

        return arena_.make<NameExpr>(token.span);
    }

    Expr* Parser::parsePrimaryExpr() {
        if (check(TokenKind::IntegerLiteral)) {
            return parseIntegerLiteralExpr();
        }

        if (check(TokenKind::True) || check(TokenKind::False)) {
            return parseBoolLiteralExpr();
        }

        if (check(TokenKind::Identifier)) {
            return parseNameExpr();
        }

        if (match(TokenKind::LeftParen)) {
            Expr* expression = parseExpression();

            expect(TokenKind::RightParen);

            return expression;
        }

        throw std::runtime_error("expected expression");
    }

    Expr* Parser::parseUnaryExpr() {
        if (check(TokenKind::Minus)) {
            const Token& opToken = advance();
            Expr* operand = parseUnaryExpr();

            SourceSpan span{opToken.span.file, opToken.span.begin, operand->span.end};
            return arena_.make<UnaryExpr>(span, UnaryOp::Negate, operand);
        }

        if (check(TokenKind::Bang)) {
            const Token& opToken = advance();
            Expr* operand = parseUnaryExpr();

            SourceSpan span{opToken.span.file, opToken.span.begin, operand->span.end};

            return arena_.make<UnaryExpr>(span, UnaryOp::LogicalNot, operand);
        }

        if (check(TokenKind::Tilde)) {
            const Token& opToken = advance();
            Expr* operand = parseUnaryExpr();

            SourceSpan span{opToken.span.file, opToken.span.begin, operand->span.end};
            return arena_.make<UnaryExpr>(span, UnaryOp::BitwiseNot, operand);
        }

        if (check(TokenKind::And)) {
            const Token& opToken = advance();
            Expr* operand = parseUnaryExpr();

            SourceSpan span{opToken.span.file, opToken.span.begin, operand->span.end};

            return arena_.make<UnaryExpr>(span, UnaryOp::AddressOf, operand);
        }

        if (check(TokenKind::Star)) {
            const Token& opToken = advance();
            Expr* operand = parseUnaryExpr();

            SourceSpan span{opToken.span.file, opToken.span.begin, operand->span.end};

            return arena_.make<UnaryExpr>(span, UnaryOp::Dereference, operand);
        }

        return parsePostfixExpr();
    }

    Expr* Parser::parseMultiplicativeExpr() {
        Expr* left = parseUnaryExpr();

        while (check(TokenKind::Star) || check(TokenKind::Slash) || check(TokenKind::Percent)) {

            const Token& opToken = advance();
            Expr* right = parseUnaryExpr();
            BinaryOp op;

            switch (opToken.kind) {
                case TokenKind::Star:
                    op = BinaryOp::Multiply;
                    break;
                case TokenKind::Slash:
                    op = BinaryOp::Divide;
                    break;
                case TokenKind::Percent:
                    op = BinaryOp::Remainder;
                    break;

                default:
                    throw std::runtime_error("invalid multiplicative operator");
            }

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, op, right);
        }

        return left;
    }

    Expr* Parser::parseAdditiveExpr() {
        Expr* left = parseMultiplicativeExpr();

        while (check(TokenKind::Plus) || check(TokenKind::Minus)) {
            const Token& opToken = advance();

            Expr* right = parseMultiplicativeExpr();

            BinaryOp op;

            switch (opToken.kind) {
                case TokenKind::Plus:
                    op = BinaryOp::Add;
                    break;

                case TokenKind::Minus:
                    op = BinaryOp::Substract;
                    break;

                default:
                    throw std::runtime_error("invalid additive operator");
            }

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, op, right);

        }
        return left;
    }

    Expr* Parser::parseRelationalExpr() {
        Expr* left = parseShiftExpr();

        while (check(TokenKind::Less) || check(TokenKind::LessEqual) || check(TokenKind::Greater) || check(TokenKind::GreaterEqual)) {
            const Token& opToken = advance();

            Expr* right = parseShiftExpr();

            BinaryOp op;

            switch (opToken.kind) {
                case TokenKind::Less:
                    op = BinaryOp::Less;
                    break;

                case TokenKind::Greater:
                    op = BinaryOp::Greater;
                    break;

                case TokenKind::LessEqual:
                    op = BinaryOp::LessEqual;
                    break;

                case TokenKind::GreaterEqual:
                    op = BinaryOp::GreaterEqual;
                    break;

                default:
                    throw std::runtime_error("invalid relational operator");
            }

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, op, right);

        }
        return left;
    }

    Expr* Parser::parseShiftExpr() {
        Expr* left = parseAdditiveExpr();

        while (check(TokenKind::ShiftLeft) || check(TokenKind::ShiftRight)) {

            const Token& opToken = advance();

            BinaryOp op = opToken.kind == TokenKind::ShiftLeft ? BinaryOp::ShiftLeft : BinaryOp::ShiftRight;

            Expr* right = parseAdditiveExpr();
            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, op, right);
        }

        return left;
    }

    Expr* Parser::parseEqualityExpr() {
        Expr* left = parseRelationalExpr();

        while (check(TokenKind::EqualEqual) || check(TokenKind::BangEqual)) {
            const Token& opToken = advance();

            Expr* right = parseRelationalExpr();

            BinaryOp op;

            switch (opToken.kind) {
                case TokenKind::EqualEqual:
                    op = BinaryOp::Equal;
                    break;

                case TokenKind::BangEqual:
                    op = BinaryOp::NotEqual;
                    break;

                default:
                    throw std::runtime_error("invalid relational operator");
            }

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, op, right);

        }
        return left;
    }

    Expr* Parser::parseLogicalAndExpr() {
        Expr* left = parseBitwiseOrExpr();

        while (check(TokenKind::AndAnd)) {
            advance();

            Expr* right = parseEqualityExpr();

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, BinaryOp::LogicalAnd, right);
        }

        return left;
    }

    Expr* Parser::parseLogicalOrExpr() {
        Expr* left = parseLogicalAndExpr();

        while (check(TokenKind::OrOr)) {
            advance();

            Expr* right = parseLogicalAndExpr();

            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, BinaryOp::LogicalOr, right);
        }

        return left;
    }

    Expr* Parser::parseBitwiseAndExpr() {
        Expr* left = parseEqualityExpr();

        while (check(TokenKind::And)) {
            advance();

            Expr* right = parseBitwiseAndExpr();
            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, BinaryOp::BitwiseAnd, right);
        }

        return left;
    }

    Expr* Parser::parseBitwiseXorExpr() {
        Expr* left = parseBitwiseAndExpr();

        while (check(TokenKind::Xor)) {
            advance();

            Expr* right = parseBitwiseAndExpr();
            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, BinaryOp::BitwiseXor, right);
        }

        return left;
    }

    Expr* Parser::parseBitwiseOrExpr() {
        Expr* left = parseBitwiseXorExpr();

        while (check(TokenKind::Or)) {
            advance();

            Expr* right = parseBitwiseXorExpr();
            SourceSpan span{left->span.file, left->span.begin, right->span.end};

            left = arena_.make<BinaryExpr>(span, left, BinaryOp::BitwiseOr, right);
        }

        return left;
    }

    Expr* Parser::parseExpression() {
        return parseLogicalOrExpr();
    }

    Expr* Parser::parsePostfixExpr() {
        Expr* expression = parsePrimaryExpr();

        while (true) {
            if (check(TokenKind::LeftParen)) {
                advance();

                std::vector<Expr*> arguments;
                if (!check(TokenKind::RightParen)) {
                    do {
                        arguments.push_back(parseExpression());
                    } while (match(TokenKind::Comma));
                }

                const Token& rightParen = expect(TokenKind::RightParen);
                SourceSpan span{expression->span.file, expression->span.begin, rightParen.span.end};

                expression = arena_.make<CallExpr>(span, expression, std::move(arguments));
            } else if (check(TokenKind::LeftBracket)) {
                advance();

                Expr* index = parseExpression();
                const Token& rightBracket = expect(TokenKind::RightBracket);
                SourceSpan span{expression->span.file, expression->span.begin, rightBracket.span.end};

                expression = arena_.make<IndexExpr>(span, expression, index);
            } else {
                break;
            }
        }

        return expression;
    }

    Expr* Parser::parseArrayInitializer() {
        const Token& leftBrace = expect(TokenKind::LeftBrace);

        std::vector<Expr*> elements;
        if (!check(TokenKind::RightBrace)) {
            do {
                if (check(TokenKind::LeftBrace)) {
                    elements.push_back(parseArrayInitializer());
                } else {
                    elements.push_back(parseExpression());
                }
            } while (match(TokenKind::Comma));
        }

        const Token& rightBrace = expect(TokenKind::RightBrace);
        SourceSpan span{leftBrace.span.file, leftBrace.span.begin, rightBrace.span.end};
        return arena_.make<ArrayInitializerExpr>(span, std::move(elements));
    }

    Stmt* Parser::parseReturnStmt() {
        const Token& returnToken = expect(TokenKind::Return);

        Expr* value = nullptr;

        if (!check(TokenKind::Semicolon)) {
            value = parseExpression();
        }

        const Token& semicolon = expect(TokenKind::Semicolon);

        SourceSpan span{returnToken.span.file, returnToken.span.begin, semicolon.span.end};

        return arena_.make<ReturnStmt>(span, value);
    }

    Stmt* Parser::parseAssignmentOrExpressionStmt(TokenKind terminator) {
        Expr* expression = parseExpression();

        if (match(TokenKind::Equal)) {
            Expr* value = parseExpression();

            const Token& endToken = expect(terminator);

            SourceSpan span{expression->span.file, expression->span.begin, endToken.span.end};

            return arena_.make<AssignmentStmt>(span, expression, value);
        }

        const Token& endToken = expect(terminator);

        SourceSpan span{expression->span.file ,expression->span.begin, endToken.span.end};

        return arena_.make<ExpressionStmt>(span, expression);
    }

    Stmt* Parser::parseStatement() {
        if (check(TokenKind::LeftBrace)) {
            return parseBlockStmt();
        }

        if (check(TokenKind::Return)) {
            return parseReturnStmt();
        }

        if (check(TokenKind::If)) {
            return parseIfStmt();
        }

        if (check(TokenKind::While)) {
            return parseWhileStmt();
        }

        if (check(TokenKind::Let) || check(TokenKind::Const)) {
            return parseDeclarationStmt();
        }

        if (check(TokenKind::Break)) {
            return parseBreakStmt();
        }

        if (check(TokenKind::Continue)) {
            return parseContinueStmt();
        }

        if (check(TokenKind::For)) {
            return parseForStmt();
        }

        return parseAssignmentOrExpressionStmt(TokenKind::Semicolon);
    }

    BlockStmt* Parser::parseBlockStmt() {
        const Token& leftBrace = expect(TokenKind::LeftBrace);

        std::vector<Stmt*> statements;

        while (!check(TokenKind::RightBrace) && !check(TokenKind::EndOfFile)) {
            statements.push_back(parseStatement());
        }

        const Token& rightBrace = expect(TokenKind::RightBrace);

        SourceSpan span{leftBrace.span.file, leftBrace.span.begin, rightBrace.span.end};

        return arena_.make<BlockStmt>(span, std::move(statements));
    }

    IfStmt* Parser::parseIfStmt() {
        const Token& ifToken = expect(TokenKind::If);

        expect(TokenKind::LeftParen);
        Expr* condition = parseExpression();
        expect(TokenKind::RightParen);

        BlockStmt* thenBranch = parseBlockStmt();

        Stmt* elseBranch = nullptr;

        if (match(TokenKind::Else)) {
            if (check(TokenKind::If)) {
                elseBranch = parseIfStmt();
            }else {
                elseBranch = parseBlockStmt();
            }
        }

        SourceSpan span{ifToken.span.file, ifToken.span.begin, elseBranch != nullptr ? elseBranch->span.end : thenBranch->span.end};
        return arena_.make<IfStmt>(span, condition, thenBranch, elseBranch);
    }

    WhileStmt* Parser::parseWhileStmt() {
        const Token& whileToken = expect(TokenKind::While);

        expect(TokenKind::LeftParen);
        Expr* condition = parseExpression();
        expect(TokenKind::RightParen);

        BlockStmt* body = parseBlockStmt();

        SourceSpan span{whileToken.span.file, whileToken.span.begin, body->span.end};

        return arena_.make<WhileStmt>(span, condition, body);
    }

    BreakStmt* Parser::parseBreakStmt() {
        const Token& breakToken = expect(TokenKind::Break);
        const Token& semicolonToken = expect(TokenKind::Semicolon);

        SourceSpan span{breakToken.span.file, breakToken.span.begin, semicolonToken.span.end};

        return arena_.make<BreakStmt>(span);
    }

    ContinueStmt* Parser::parseContinueStmt() {
        const Token& continueToken = expect(TokenKind::Continue);
        const Token& semicolonToken = expect(TokenKind::Semicolon);

        SourceSpan span{continueToken.span.file, continueToken.span.begin, semicolonToken.span.end};

        return arena_.make<ContinueStmt>(span);
    }

    ForStmt* Parser::parseForStmt() {
        const Token& forToken = expect(TokenKind::For);

        expect(TokenKind::LeftParen);
        Stmt* initializer;
        if (check(TokenKind::Let) || check(TokenKind::Const)) {
            initializer = parseDeclarationStmt();
        } else {
            initializer = parseAssignmentOrExpressionStmt(TokenKind::Semicolon);
        }

        Expr* condition = parseExpression();
        expect(TokenKind::Semicolon);

        Stmt* increment = parseAssignmentOrExpressionStmt(TokenKind::RightParen);

        BlockStmt* body = parseBlockStmt();

        SourceSpan span{forToken.span.file, forToken.span.begin, body->span.end};
        return arena_.make<ForStmt>(span, initializer, condition, increment, body);
    }

    TypeSyntax* Parser::parseTypeSyntax() {
        if (check(TokenKind::Star)) {
            const Token& pointerToken = advance();
            TypeSyntax* pointee = parseTypeSyntax();

            SourceSpan span{pointerToken.span.file, pointerToken.span.begin, pointee->span.end};

            return arena_.make<PointerTypeSyntax>(span, pointee);
        }

        TypeSyntax* base;
        SourceSpan span{};
        if (check(TokenKind::LeftParen)) {
            const Token& leftParenToken = advance();
            base = parseTypeSyntax();
            const Token& rightParenToken = expect(TokenKind::RightParen);

            span = SourceSpan{leftParenToken.span.file, leftParenToken.span.begin, rightParenToken.span.end};
        }else {
            const Token& nameToken = expect(TokenKind::Identifier);
            base = arena_.make<NameTypeSyntax>(nameToken.span);
            span = nameToken.span;
        }

        std::vector<std::uint64_t> dimensions;
        while (check(TokenKind::LeftBracket)) {
            advance();

            const Token& sizeToken = expect(TokenKind::IntegerLiteral);
            std::string_view text = sourceManager_.getText(sizeToken.span);
            std::uint64_t elementCount{};

            for (char c : text) {
                int digit = c - '0';

                if (elementCount > (INT64_MAX - digit) / 10) {
                    throw std::runtime_error("integer literal out of range");
                }

                elementCount = elementCount * 10 + digit;
            }

            dimensions.push_back(elementCount);
            const Token& rightBracketToken = expect(TokenKind::RightBracket);
            span.end = rightBracketToken.span.end;
        }

        for (std::size_t i = dimensions.size(); i > 0; i--) {
            base = arena_.make<ArrayTypeSyntax>(span, base, dimensions[i - 1]);
        }

        return base;
    }

    Stmt* Parser::parseDeclarationStmt() {
        const Token& keyword = tokens_[current_];
        bool isMutable;

        if (match(TokenKind::Let)) {
            isMutable = true;
        }else {
            expect(TokenKind::Const);
            isMutable = false;
        }

        const Token& name = expect(TokenKind::Identifier);
        expect(TokenKind::Colon);
        TypeSyntax* type = parseTypeSyntax();
        expect(TokenKind::Equal);

        Expr* initializer;

        if (check(TokenKind::LeftBrace)) {
            initializer = parseArrayInitializer();
        } else {
            initializer = parseExpression();
        }

        const Token& semicolon = expect(TokenKind::Semicolon);

        SourceSpan span{keyword.span.file, keyword.span.begin, semicolon.span.end};
        VarDecl* declaration = arena_.make<VarDecl>(span, name.span, type, initializer, isMutable);
        return arena_.make<DeclStmt>(span, declaration);
    }

    ParamDecl* Parser::parseParameterDecl() {
        const Token& name = expect(TokenKind::Identifier);

        expect(TokenKind::Colon);

        TypeSyntax* type = parseTypeSyntax();

        SourceSpan span{name.span.file, name.span.begin, type->span.end};

        return arena_.make<ParamDecl>(span, name.span, type);
    }

    FunctionDecl* Parser::parseFunctionDecl() {
        const Token& fnToken = expect(TokenKind::Fn);

        const Token& name = expect(TokenKind::Identifier);

        expect(TokenKind::LeftParen);

        std::vector<ParamDecl*> parameters;

        if (!check(TokenKind::RightParen)) {
            do {
                parameters.push_back(parseParameterDecl());
            }while (match(TokenKind::Comma));
        }

        expect(TokenKind::RightParen);
        expect(TokenKind::Arrow);

        TypeSyntax* returnType = parseTypeSyntax();

        BlockStmt* body = parseBlockStmt();

        SourceSpan span{fnToken.span.file, fnToken.span.begin, body->span.end};

        return arena_.make<FunctionDecl>(span, name.span, std::move(parameters), returnType, body);
    }

    Decl* Parser::parseTopLevelDecl() {
        if (check(TokenKind::Fn)) {
            return parseFunctionDecl();
        }

        throw std::runtime_error("Expected top-level declaration");
    }

    TranslationUnit Parser::parseTranslationUnit() {
        TranslationUnit unit{tokens_[current_].span.file, {}};

        while (!check(TokenKind::EndOfFile)) {
            unit.declarations.push_back(parseTopLevelDecl());
        }

        return unit;
    }
}