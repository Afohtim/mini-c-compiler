#include "sema.h"
#include <vector>
#include <span>
#include <cassert>

namespace {
    struct SemaInfo {
        const dsl::TokensData &tokens_data;
        const dsl::ParserData &parser_data;
        dsl::SemaData &sema_data;
        std::vector<std::pair<int, int>> scope_id_stack;
        std::vector<int> id_top;
        std::vector<int> id_top_func_copy;
        std::vector<int> id_current;
        int top_scope_ptr = 0;
        int loop_counter = 0;

    };

    int lhs(const SemaInfo &info, int ast_node) {
        return info.parser_data.nodes[ast_node].left;
    }

    int rhs(const SemaInfo &info, int ast_node) {
        return info.parser_data.nodes[ast_node].right;
    }

    int int_value(const SemaInfo &info, int ast_node) {
        return info.tokens_data.int_values[info.tokens_data.tokens_info[info.parser_data.nodes[ast_node].token_ref]];
    }

    std::string_view name(const SemaInfo &info, int ast_node) {
        return info.tokens_data.identifiers[info.tokens_data.tokens_info[info.parser_data.nodes[ast_node].token_ref]];
    }

    int token_info(const SemaInfo &info, int ast_node) {
        return info.tokens_data.tokens_info[info.parser_data.nodes[ast_node].token_ref];
    }

    std::span<const int> children(const SemaInfo &info, int ast_node) {
        return {info.parser_data.children.begin() + lhs(info, ast_node), info.parser_data.children.begin() + rhs(info, ast_node)};
    }

    bool declared_in_scope(const SemaInfo &info, int id_intern) {
        for (int i = info.top_scope_ptr; i < info.scope_id_stack.size(); ++i) {
            if (info.scope_id_stack[i].first == id_intern) {
                return true;
            }
        }
        return false;
    }

    dsl::ASTNodeType ast_type(const SemaInfo &info, int ast_node) {
        assert(ast_node >= 0);
        assert(ast_node < info.parser_data.types.size());
        return info.parser_data.types[ast_node];
    }


    bool sema_expression(SemaInfo &info, int ast_node);

    bool sema_lvalue(SemaInfo &info, int ast_node) {
        // TODO arrays
        assert(ast_type(info, ast_node) == dsl::ASTNodeType::Identifier);
        return sema_expression(info, ast_node);
    }

    bool sema_type(SemaInfo &info, int ast_node) {
        assert(ast_type(info, ast_node) == dsl::ASTNodeType::IntType);
        info.sema_data.types[ast_node] = dsl::SemaType::Int32;
        return true;;
    }

    bool sema_expression(SemaInfo &info, int ast_node) {
        bool ret = true;
        if (ast_node == -1) {
            // empty expression
            return true;
        }
        switch (ast_type(info, ast_node)) {
            case dsl::ASTNodeType::IntLiteral: {
                info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                return ret;
            }
            case dsl::ASTNodeType::Identifier: {
                info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                int intern = token_info(info, ast_node);
                // TODO error message
                assert(info.id_current[intern] != -1);
                info.sema_data.id[ast_node] = info.id_current[intern];
                return ret;
            }
            case dsl::ASTNodeType::FunctionCall: {
                bool function_exists = false;
                int intern = token_info(info, ast_node);
                int sema_id = info.id_current[intern];
                for (auto func_info : info.sema_data.function_info) {
                    if (func_info.intern == intern && func_info.id == sema_id) {
                        function_exists = true;
                        break;
                    }
                }
                if (function_exists) {
                    for (auto child : children(info, ast_node)) {
                        sema_expression(info, child);
                    }
                    info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                }
                ret &= function_exists;
                return ret;
            }
            case dsl::ASTNodeType::Multiplication:
            case dsl::ASTNodeType::Division:
            case dsl::ASTNodeType::Modulo:
            case dsl::ASTNodeType::BinaryPlus:
            case dsl::ASTNodeType::BinaryMinus:
            case dsl::ASTNodeType::BitwiseLeftShift:
            case dsl::ASTNodeType::BitwiseRightShift:
            case dsl::ASTNodeType::GreaterThan:
            case dsl::ASTNodeType::LessThan:
            case dsl::ASTNodeType::GreaterThanEquals:
            case dsl::ASTNodeType::LessThanEquals:
            case dsl::ASTNodeType::Equals:
            case dsl::ASTNodeType::NotEquals:
            case dsl::ASTNodeType::BitwiseAnd:
            case dsl::ASTNodeType::BitwiseXor:
            case dsl::ASTNodeType::BitwiseOr:
            case dsl::ASTNodeType::And:
            case dsl::ASTNodeType::Or:
            {
                ret &= sema_expression(info, lhs(info, ast_node));
                ret &= sema_expression(info, rhs(info, ast_node));
                info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                return ret;
            }
            case dsl::ASTNodeType::UnaryPlus:
            case dsl::ASTNodeType::UnaryMinus:
            case dsl::ASTNodeType::Not:
            case dsl::ASTNodeType::BitwiseNot:
            case dsl::ASTNodeType::PrefixPlusPlus:
            case dsl::ASTNodeType::PrefixMinusMinus:
            case dsl::ASTNodeType::PostfixPlusPlus:
            case dsl::ASTNodeType::PostfixMinusMinus: {
                ret &= sema_expression(info, lhs(info, ast_node));
                info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                return ret;
            }
            case dsl::ASTNodeType::Assignment: {
                ret &= sema_lvalue(info, lhs(info, ast_node));
                ret &= sema_expression(info, rhs(info, ast_node));
                info.sema_data.types[ast_node] = dsl::SemaType::Int32;
                return ret;
            }
            default: return false;
        }
        return ret;
    }

    bool sema_declaration(SemaInfo &info, int ast_node) {
        bool ret = true;


        int intern = token_info(info, ast_node);

        if (declared_in_scope(info, intern)) {
            // TODO error message
            return false;
        }

        info.scope_id_stack.emplace_back(intern, info.id_current[intern]);
        info.sema_data.id[ast_node] = ++info.id_top[intern];
        info.id_current[intern] = info.id_top[intern];

        ret &= sema_type(info, lhs(info, ast_node));
        info.sema_data.types[ast_node] = info.sema_data.types[lhs(info, ast_node)];

        if (rhs(info, ast_node) != -1)
            ret &= sema_expression(info, rhs(info, ast_node));
        info.sema_data.types[ast_node] = dsl::SemaType::Void;

        return ret;
    }

    bool sema_block(SemaInfo &info, int ast_node, int function_scope_ptr=-1);

    bool sema_statement(SemaInfo &info, int ast_node) {
        bool ret = true;
        switch (ast_type(info, ast_node)) {
            case dsl::ASTNodeType::Return: {
                return sema_expression(info, lhs(info, ast_node));
            }
            case dsl::ASTNodeType::If: {
                auto if_children = children(info, ast_node);
                ret &= sema_expression(info, if_children[0]);
                ret &= sema_statement(info, if_children[1]);
                if (if_children.size() > 2) {
                    ret &= sema_statement(info, if_children[2]);
                }
                return ret;
            }
            case dsl::ASTNodeType::Block: {
                return sema_block(info, ast_node);
            }
            case dsl::ASTNodeType::While: {
                ret &= sema_expression(info, lhs(info, ast_node));
                info.loop_counter++;
                ret &= sema_statement(info, rhs(info, ast_node));
                info.loop_counter--;
                return ret;
            }
            case dsl::ASTNodeType::For: {
                auto for_children = children(info, ast_node);
                int prev_scope = info.top_scope_ptr;
                info.top_scope_ptr = info.scope_id_stack.size();
                if (for_children[0] != -1) {
                    if (ast_type(info, for_children[0]) == dsl::ASTNodeType::Declaration) {
                        ret &= sema_declaration(info, for_children[0]);
                    }
                    else {
                        ret &= sema_expression(info, for_children[0]);
                    }
                }
                ret &= sema_expression(info, for_children[1]);
                ret &= sema_expression(info, for_children[2]);
                info.loop_counter++;
                ret &= sema_statement(info, for_children[3]);
                info.loop_counter--;

                while (info.top_scope_ptr < static_cast<int>(info.scope_id_stack.size())) {
                    auto [intern, prev_scope_id] = info.scope_id_stack.back();
                    info.id_current[intern] = prev_scope_id;
                    info.scope_id_stack.pop_back();
                }

                info.top_scope_ptr = prev_scope;



            }

            case dsl::ASTNodeType::Break:
            case dsl::ASTNodeType::Continue: {
                ret &= info.loop_counter > 0;
                return ret;
            }

            default: return sema_expression(info, ast_node);
        }
        return ret;
    }

    bool sema_block(SemaInfo &info, int ast_node, int function_scope_ptr) {
        bool ret = true;

        int prev_scope = info.top_scope_ptr;
        if (function_scope_ptr == -1) {
            info.top_scope_ptr = info.scope_id_stack.size();
        }
        else {
            info.top_scope_ptr = function_scope_ptr;
        }


        for (int block_item : children(info, ast_node)) {
            if (ast_type(info, block_item) == dsl::ASTNodeType::Declaration) {
                ret &= sema_declaration(info, block_item);
            }
            else {
                ret &= sema_statement(info, block_item);
            }
        }

        // info.top_score_ptr should be the same as before the block items loop
        while (info.top_scope_ptr < static_cast<int>(info.scope_id_stack.size())) {
            auto [intern, prev_scope_id] = info.scope_id_stack.back();
            info.id_current[intern] = prev_scope_id;
            info.scope_id_stack.pop_back();
        }

        info.top_scope_ptr = prev_scope;
        info.sema_data.types[ast_node] = dsl::SemaType::Void;

        return ret;
    }

    bool sema_function(SemaInfo &info, int ast_node) {
        bool ret = true;
        int intern = token_info(info, ast_node);

        if (declared_in_scope(info, intern)) {
            // TODO error message
            return false;
        }

        info.scope_id_stack.emplace_back(intern, info.id_current[intern]);
        info.sema_data.id[ast_node] = ++info.id_top[intern];
        info.id_current[intern] = info.id_top[intern];

        int func_info_id = info.sema_data.function_info.size();
        info.sema_data.function_info.emplace_back(-1, -1, intern, info.sema_data.id[ast_node]);



        auto func_children = children(info, ast_node);
        // TODO save the function params types and function type

        info.id_top_func_copy = info.id_top;

        ret &= sema_type(info, func_children.front());
        int scope_ptr = info.scope_id_stack.size();
        ret &= sema_block(info, func_children.back(), scope_ptr);

        int left = info.sema_data.function_id_info.size();

        for (int i = 0; i < info.id_top.size(); ++i) {
            if (info.id_top[i] > info.id_top_func_copy[i]) {
                info.sema_data.function_id_info.emplace_back(i, info.id_top_func_copy[i] + 1, info.id_top[i] + 1);
            }
        }
        info.sema_data.function_info[func_info_id].left = left;
        info.sema_data.function_info[func_info_id].right = info.sema_data.function_id_info.size();



        // I think it's a declaration so it shouldn't return the type?
        info.sema_data.types[ast_node] = dsl::SemaType::Void;
        return ret;

    }
}

bool dsl::sema(TokensData &tokens_data, ParserData &parser_data, SemaData &sema_data) {
    bool ret = true;

    SemaInfo info(tokens_data, parser_data, sema_data);
    sema_data.types = std::vector (parser_data.nodes.size(), SemaType::Void);
    sema_data.id = std::vector (parser_data.nodes.size(), -1);
    info.id_top = std::vector (tokens_data.identifiers.size(), -1);
    info.id_top_func_copy = info.id_top;
    info.id_current = std::vector (tokens_data.identifiers.size(), -1);

    const int program_node = 0;
    assert(parser_data.types[program_node] == ASTNodeType::Program);

    for (int function : children(info, program_node)) {
        if (parser_data.types[function] == ASTNodeType::Function)
            ret &= sema_function(info, function);
        else {
            // TODO exception
            return false;
        }
    }
    // TODO check the type of the function
    info.sema_data.types[program_node] = dsl::SemaType::Int32;

    return ret;
}
