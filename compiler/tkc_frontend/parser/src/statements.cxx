#include "parser.hxx"
#include <stdexcept>

stmtptr parser::expressionStatement() {
    ExprPtr expr = expression();

    consume(tokenType::semicolon);

    auto stmt = std::make_unique<expressionstmt>();
    stmt->expression = std::move(expr);

    return stmt;
}


stmtptr parser::returnStatement() {
    ExprPtr value = nullptr;

    if (!check(tokenType::semicolon)) {
        value = expression();
    }

    consume(tokenType::semicolon);

    auto stmt = std::make_unique<returnstmt>();
    stmt->value = std::move(value);

    return stmt;
}

stmtptr parser::whileStatement() {
    consume(tokenType::leftparen);

    ExprPtr condition = expression();

    consume(tokenType::rightparen);

    stmtptr body = statement();

    auto whiles = std::make_unique<whileStmt>();

    whiles->condition = std::move(condition);
    whiles->body = std::move(body);

    return whiles;
}

stmtptr parser::ifStatement() {
    consume(tokenType::leftparen);

    ExprPtr condition = expression();

    consume(tokenType::rightparen);

    stmtptr thenBranch = statement();

    stmtptr elseBranch = nullptr;

    if (match(tokenType::ELSE)) {
        elseBranch = statement();
    }

    auto stmt = std::make_unique<Ifstmt>();

    stmt->condition = std::move(condition);
    stmt->thenBranch = std::move(thenBranch);
    stmt->elseBranch = std::move(elseBranch);

    return stmt;
}

stmtptr parser::forStatement() {
    consume(tokenType::leftparen);

    stmtptr initializer = nullptr;

    if (!check(tokenType::semicolon)) {
        if (check(tokenType::Const) ||
            isTypeStart()
    ) {

            initializer = variableDeclaration();

        }
        
        else {
            ExprPtr expr = expression();

            consume(tokenType::semicolon);

            auto expressionStmt = std::make_unique<expressionstmt>();
            expressionStmt->expression = std::move(expr);

            initializer = std::move(expressionStmt);
        }
    } 
    else {
        consume(tokenType::semicolon);
    }

    ExprPtr condition = nullptr;

    if (!check(tokenType::semicolon)) {
        condition = expression();
    }

    consume(tokenType::semicolon);

    ExprPtr increment = nullptr;

    if (!check(tokenType::rightparen)) {
        increment = expression();
    }

    consume(tokenType::rightparen);

    stmtptr body = statement();

    auto loop = std::make_unique<forStmt>();

    loop->initializer = std::move(initializer);
    loop->condition = std::move(condition);
    loop->increment = std::move(increment);
    loop->body = std::move(body);

    return loop;
}



stmtptr parser::statement() {
    if (match(tokenType::IF)) return ifStatement();
    if (match(tokenType::WHILE)) return whileStatement();
    if (match(tokenType::FOR)) return forStatement();
    if (match(tokenType::Return)) return returnStatement();
    if (match(tokenType::leftbrace)) return blockStatement();

    return expressionStatement();
}

stmtptr parser::functionDeclaration() {

    typeinfo returnType;

    if (!isTypeStart()) {
    throw std::runtime_error("Expected return type");
    }

    returnType = parseType();
    
   
    token name = consume(tokenType::IDENTIFIER);

    consume(tokenType::leftparen);


    std::vector<parameters> Parameters;

    if (!check(tokenType::rightparen)) {

        do {

            typeinfo paramType = parseType();

            token paramName = consume(tokenType::IDENTIFIER);

            Parameters.push_back({
                global_object_register.add_object({types::Parameter, paramName.location}),
                paramType,
                paramName
            });

        } while (match(tokenType::comma));
    }

    consume(tokenType::rightparen);
    consume(tokenType::leftbrace);

    std::vector<stmtptr> body;

    while (!check(tokenType::rightbrace) && !isAtEnd()) {
        body.push_back(declaration());
    }

    consume(tokenType::rightbrace);

    auto function = std::make_unique<fnstmt>();

    function->name = name;
    function->returnType = returnType;
    function->parameters = std::move(Parameters);
    function->body = std::move(body);
    function->id = global_object_register.add_object({types::Function, name.location});

    return function;
}


stmtptr parser::variableDeclaration() {
    bool isconstant = match(tokenType::Const);

    typeinfo type = parseType();
    token name = consume(tokenType::IDENTIFIER);

    ExprPtr initializer = nullptr;

    if (match(tokenType::ASSIGN)) {
        initializer = expression();
    }

    consume(tokenType::semicolon);

    auto varDecl = std::make_unique<varDeclStmt>();
    varDecl->type = type;
    varDecl->name = name;
    varDecl->initializer = std::move(initializer);
    varDecl->isconst = isconstant;
    varDecl->id = global_object_register.add_object({types::Variable, name.location});

    return varDecl;
}



stmtptr parser::declaration()
{
    // SourceLoader must expand all file directives.
    if (
        check(tokenType::USE) ||
        check(tokenType::INC)
    )
    {
        throw std::runtime_error(
            "Unexpanded file directive. "
            "Use SourceLoader::load() before parsing."
        );
    }

    if (isHeapAllocationDeclaration())
    {
        advance();

        return heapAllocationDeclaration();
    }

    if (match(tokenType::FNTYPE))
    {
        return functionDeclaration();
    }

    if (
        isTypeStart() ||
        check(tokenType::Const)
    )
    {
        return variableDeclaration();
    }

    return statement();
}

stmtptr parser::blockStatement() {
    std::vector<stmtptr> statements;

    while (!check(tokenType::rightbrace) && !isAtEnd()) {
        statements.push_back(declaration());
    }

    consume(tokenType::rightbrace);

    auto block = std::make_unique<Blockstmt>();
    block->statements = std::move(statements);

    return block;
}




program parser::mainparse() {
    current = 0;
    
    program result;

    while (!isAtEnd()) {
        std::size_t start = current;

        result.statements.push_back(
            declaration()
        );

        if (current == start) {
            throw std::runtime_error(
                "Parser made no progress"
            );
        }
    }

    return result;
}