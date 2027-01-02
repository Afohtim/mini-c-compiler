#include "parser.h"
#include <cassert>
#include <stdint.h>
// TODO change asserts to some kind of error handling
namespace {
    struct ParseInfo {
        int current_token = 0;
        const dsl::TokensData &tokens_info;
        dsl::ParserData &parser_data;
    };

    struct BinaryOp {
        int precedence;
        dsl::ASTNodeType type;
    };

    BinaryOp precedence(dsl::TokenType type) {
        using T = dsl::TokenType;
        using N = dsl::ASTNodeType;

        switch (type) {
            case T::Star: return {10, N::Multiplication};
            case T::Division: return {10, N::Division};
            case T::Modulo: return {10, N::Modulo};

            case T::Plus: return {9, N::BinaryPlus};
            case T::Minus: return {9, N::BinaryMinus};

            case T::BitwiseLeftShift: return {8, N::BitwiseLeftShift};
            case T::BitwiseRightShift: return {8, N::BitwiseRightShift};

            case T::LessThan: return {7, N::LessThan};
            case T::GreaterThan: return {7, N::GreaterThan};
            case T::LessThanEquals: return {7, N::LessThanEquals};
            case T::GreaterThanEquals: return {7, N::GreaterThanEquals};

            case T::Equals: return {6, N::Equals};
            case T::NotEquals: return {6, N::NotEquals};

            case T::Ampersand: return {5, N::BitwiseAnd};
            case T::BitwiseXor: return {4, N::BitwiseXor};
            case T::BitwiseOr: return {3, N::BitwiseOr};
            case T::And: return {2, N::And};
            case T::Or: return {1, N::Or};

            default: return {.precedence = -1};
        }
    }

    int create_ast_node(const ParseInfo &info, dsl::ASTNodeType type, bool push_scratch=false) {
        int node_id = info.parser_data.nodes.size();
        info.parser_data.nodes.push_back({info.current_token});
        info.parser_data.parent.push_back(-1);
        info.parser_data.types.push_back(type);

        if (push_scratch)
            info.parser_data.scratch_stack.push_back(node_id);
        return node_id;
    }

    // int scratch_node_init(ParseInfo &info, int node_id) {
    //     return info.parser_data.scratch_stack.size();
    // }

    void connect_parent_child(ParseInfo &info, int parent, int scratch_ptr) {
        info.parser_data.nodes[parent].left = info.parser_data.children.size();
        info.parser_data.nodes[parent].right = (int) info.parser_data.children.size() +
                                                (info.parser_data.scratch_stack.size() - scratch_ptr);
        // TODO think about the memory allocation
        info.parser_data.children.insert(info.parser_data.children.end(),
            std::make_move_iterator(info.parser_data.scratch_stack.begin()+scratch_ptr),
            std::make_move_iterator(info.parser_data.scratch_stack.end()));
        info.parser_data.scratch_stack.erase(info.parser_data.scratch_stack.begin()+scratch_ptr,
            info.parser_data.scratch_stack.end());
        // info.parser_data.children[parent].push_back(child);
        // TODO decide if the parent array is needed
        // info.parser_data.parent[child] = parent;
    }

    dsl::TokenType current_token(ParseInfo &info) {
        return info.tokens_info.tokens [info.current_token];
    }

    bool expect_token(ParseInfo &info, dsl::TokenType token_type) {
        // TODO add the wrong token handling
        assert(current_token(info) == token_type);
        return true;
    }

    bool lookahead_type(ParseInfo &info) {
        return current_token(info) >= dsl::TokenType::TypesStart && current_token(info) <= dsl::TokenType::TypesEnd;
    }

    int parse_expression(ParseInfo &info);

    int parse_type(ParseInfo &info) {
        if (current_token(info) == dsl::TokenType::IntKeyword) {
            int node = create_ast_node(info, dsl::ASTNodeType::IntType);
            info.current_token++;
            return node;
        }
        return -1;
    }

    int parse_primary(ParseInfo &info) {
        // TODO finish primary. just parsing ints rn
        switch (current_token(info)) {
            case dsl::TokenType::IntLiteral: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::IntLiteral);
                info.current_token++;
                return node_id;
            }
            case dsl::TokenType::Identifier: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::Identifier);
                info.current_token++;
                return node_id;
            }
            case dsl::TokenType::ParenthesisOpen: {
                info.current_token++;
                int node_id = parse_expression(info);
                expect_token(info, dsl::TokenType::ParenthesisClose);
                info.current_token++;
                return node_id;
            }
            default: return -1;
        }

        // TODO handle the wrong token; either throw <token_type> expected
        // or make a broken node that redirects to the needed token type
        return -1;
    }

    int parse_postfix(ParseInfo &info) {
        int node = parse_primary(info);
        if (current_token(info) == dsl::TokenType::ParenthesisOpen) {
            info.current_token++;
            info.parser_data.types[node] = dsl::ASTNodeType::FunctionCall;
            int scratch_ptr = info.parser_data.scratch_stack.size();
            if (current_token(info) != dsl::TokenType::ParenthesisClose) {
                info.parser_data.scratch_stack.push_back(parse_expression(info));
            }
            while (current_token(info) != dsl::TokenType::ParenthesisClose) {
                expect_token(info, dsl::TokenType::Comma);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_expression(info));
            }
            expect_token(info, dsl::TokenType::ParenthesisClose);
            info.current_token++;
            connect_parent_child(info, node, scratch_ptr);
        }
        return node;
    }


    int parse_unary(ParseInfo &info) {
        int node = parse_return_code(dsl::ParseReturnCode::EmptyNode);
        switch (current_token(info)) {
            case dsl::TokenType::Plus: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::UnaryPlus);
                break;

            }
            case dsl::TokenType::Minus: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::UnaryMinus);
                break;
            }
            case dsl::TokenType::Not: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::Not);
                break;
            }
            case dsl::TokenType::BitwiseNot: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::BitwiseNot);
                break;
            }
            case dsl::TokenType::PlusPlus: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::PrefixPlusPlus);
                break;
            }
            case dsl::TokenType::MinusMinus: {
                info.current_token++;
                node = create_ast_node(info, dsl::ASTNodeType::PrefixMinusMinus);
                break;
            }
            default: {
                return parse_postfix(info);
            }
        }
        info.parser_data.nodes[node].left = parse_unary(info);
        return node;
    }

    int parse_binary_operator(ParseInfo &info, int min_precedence = 0) {
        int left = parse_unary(info);
        auto [current_precedence, ast_type] = precedence(current_token(info));
        while (current_precedence != -1) {
            if (current_precedence >= min_precedence) {
                int node = create_ast_node(info, ast_type);
                info.current_token++;
                info.parser_data.nodes[node].left = left;
                info.parser_data.nodes[node].right = parse_binary_operator(info, current_precedence+1);
                left = node;
            }
            else {
                return left;
            }
            auto op = precedence(current_token(info));
            current_precedence = op.precedence;
            ast_type = op.type;
        }
        return left;
    }

    int parse_assignment(ParseInfo &info) {
        // TODO works for int only right now. will need change when the lvalues gonna be
        int lnode =  parse_binary_operator(info);
        if (current_token(info) == dsl::TokenType::Assign) {
            int node = create_ast_node(info, dsl::ASTNodeType::Assignment);
            info.parser_data.nodes[node].left = lnode;
            info.current_token++;
            info.parser_data.nodes[node].right = parse_assignment(info);
            return node;

        }
        else {
            return lnode;
        }
    }

    int parse_expression(ParseInfo &info) {
        return parse_assignment(info);
    }

    int parse_declaration(ParseInfo &info);

    int parse_for_init(ParseInfo &info) {
        if (lookahead_type(info)) {
            return parse_declaration(info);
        }

        int node_id = parse_expression(info);
        expect_token(info, dsl::TokenType::Semicolon);
        info.current_token++;
        return node_id;
    }

    int parse_block(ParseInfo &info);

    int parse_statement(ParseInfo &info) {
        switch (current_token(info)) {
            case dsl::TokenType::IfKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::If);
                int scratch_ptr = info.parser_data.scratch_stack.size();
                info.current_token++;
                expect_token(info, dsl::TokenType::ParenthesisOpen);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_expression(info));
                expect_token(info, dsl::TokenType::ParenthesisClose);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_statement(info));
                if (current_token(info) == dsl::TokenType::ElseKeyword) {
                    info.current_token++;
                    info.parser_data.scratch_stack.push_back(parse_statement(info));
                }
                connect_parent_child(info, node_id, scratch_ptr);
                return node_id;
            }
            case dsl::TokenType::BraceOpen : {
                return parse_block(info);
            }
            case dsl::TokenType::WhileKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::While);
                info.current_token++;
                expect_token(info, dsl::TokenType::ParenthesisOpen);
                info.current_token++;
                info.parser_data.nodes[node_id].left = parse_expression(info);
                expect_token(info, dsl::TokenType::ParenthesisClose);
                info.current_token++;
                info.parser_data.nodes[node_id].right = parse_statement(info);
                return node_id;
            }
            case dsl::TokenType::ForKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::For);
                int scratch_ptr = info.parser_data.scratch_stack.size();

                info.current_token++;
                expect_token(info, dsl::TokenType::ParenthesisOpen);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_for_init(info));
                info.parser_data.scratch_stack.push_back(parse_expression(info));
                expect_token(info, dsl::TokenType::Semicolon);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_expression(info));
                expect_token(info, dsl::TokenType::ParenthesisClose);
                info.current_token++;
                info.parser_data.scratch_stack.push_back(parse_statement(info));

                connect_parent_child(info, node_id, scratch_ptr);
                return node_id;
            }
            case dsl::TokenType::BreakKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::Break);
                info.current_token++;
                expect_token(info, dsl::TokenType::Semicolon);
                info.current_token++;
                return node_id;
            }
            case dsl::TokenType::ContinueKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::Continue);
                info.current_token++;
                expect_token(info, dsl::TokenType::Semicolon);
                info.current_token++;
                return node_id;
            }
            case dsl::TokenType::ReturnKeyword: {
                int node_id = create_ast_node(info, dsl::ASTNodeType::Return);
                info.current_token++;
                int expr_node = parse_expression(info);
                expect_token(info, dsl::TokenType::Semicolon);
                info.current_token++;

                info.parser_data.nodes[node_id].left = expr_node;

                return node_id;
            }
            default: {
                int node = parse_return_code(dsl::ParseReturnCode::EmptyNode);
                if (current_token(info) != dsl::TokenType::Semicolon)
                    node = parse_expression(info);
                expect_token(info, dsl::TokenType::Semicolon);
                info.current_token++;
                return node;
            }
        }


    }

    int parse_declaration(ParseInfo &info) {
        int node_id = create_ast_node(info, dsl::ASTNodeType::Declaration);
        int type_node = parse_type(info);
        info.parser_data.nodes[node_id].left = type_node;

        expect_token(info, dsl::TokenType::Identifier);
        info.parser_data.nodes[node_id].token_ref = info.current_token++;

        if (current_token(info) == dsl::TokenType::Assign) {
            info.current_token++;
            int expr_node = parse_expression(info);
            info.parser_data.nodes[node_id].right = expr_node;
        }
        expect_token(info, dsl::TokenType::Semicolon);
        info.current_token++;
        return node_id;
    }

    int parse_block_item(ParseInfo &info) {
        if (lookahead_type(info)) {
            return parse_declaration(info);
        }
        else {
            return parse_statement(info);
        }
    }

    int parse_block(ParseInfo &info) {
        expect_token(info, dsl::TokenType::BraceOpen);
        int node_id = create_ast_node(info, dsl::ASTNodeType::Block);
        int scratch_ptr = info.parser_data.scratch_stack.size();
        info.current_token++;
        while (current_token(info) != dsl::TokenType::BraceClose
            && current_token(info) != dsl::TokenType::Eof) {
            int block_node = parse_block_item(info);
            info.parser_data.scratch_stack.push_back(block_node);
        }
        expect_token(info, dsl::TokenType::BraceClose);
        connect_parent_child(info, node_id, scratch_ptr);
        info.current_token++;
        return node_id;
    }

    int parse_function(ParseInfo &info) {
        int node_id = create_ast_node(info, dsl::ASTNodeType::Function);
        int scratch_ptr = info.parser_data.scratch_stack.size();
        int type_node = parse_type(info);
        info.parser_data.scratch_stack.push_back(type_node);
        expect_token(info, dsl::TokenType::Identifier);
        info.parser_data.nodes[node_id].token_ref = info.current_token;
        info.current_token++;

        expect_token(info, dsl::TokenType::ParenthesisOpen);
        info.current_token++;
        // TODO parse function parameters
        expect_token(info, dsl::TokenType::ParenthesisClose);
        info.current_token++;

        if(current_token(info) == dsl::TokenType::BraceOpen) {
            int block_node = parse_block(info);
            info.parser_data.scratch_stack.push_back(block_node);
        } else if (current_token(info) != dsl::TokenType::Semicolon) {
            info.current_token++;
        } else {
            // TODO handle error
            // add error node as a child?
        }
        connect_parent_child(info, node_id, scratch_ptr);

        return node_id;
    }

}

int dsl::ast_get_child(const ParserData &data, int parent, int child_id) {
    switch (data.types[parent]) {
        case ASTNodeType::Program:
        case ASTNodeType::Function:
        case ASTNodeType::Block:
        case ASTNodeType::Declaration: {
            return data.children[data.nodes[parent].left + child_id];
        }
        case ASTNodeType::Assignment:
        case ASTNodeType::Return:
        case ASTNodeType::Identifier:
        case ASTNodeType::IntLiteral:
        case ASTNodeType::IntType: {
            if (child_id == 0) {
                return data.children[data.nodes[parent].left];
            }
            if (child_id == 1) {
                return data.children[data.nodes[parent].right];
            }
            return -1;
        }
    }
    return -1;
}



std::string_view dsl::primary_data(const ParserData &data, const TokensData &tokens_data, int node) {
    switch (data.types[node]) {
        case ASTNodeType::IntLiteral: {
            // TODO design how to handle it
            return std::to_string(tokens_data.int_values[data.nodes[node].token_ref]);
        }
        case ASTNodeType::Identifier: {
            return tokens_data.identifiers[tokens_data.tokens_info[data.nodes[node].token_ref]];
        }
        // TODO handle
        default: return {};
    }
}

int dsl::parse_return_code(ParseReturnCode code) {
    return -static_cast<int>(code);
}

bool dsl::parse(const TokensData &tokens_data, ParserData &parser_data) {
    ParseInfo info(0, tokens_data, parser_data);
    int node = create_ast_node(info, dsl::ASTNodeType::Program);
    int scratch_ptr = info.parser_data.scratch_stack.size();
    while (current_token(info) != dsl::TokenType::Eof) {
        int func_node = parse_function(info);
        info.parser_data.scratch_stack.push_back(func_node);
    }
    connect_parent_child(info, node, scratch_ptr);
    return true;
}
