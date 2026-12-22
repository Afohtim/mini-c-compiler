#include "codegen.h"
#include <cassert>
#include <span>


namespace {
    struct CodegenInfo {
        const dsl::TokensData &tokens_data;
        const dsl::ParserData &parser_data;
        const dsl::SemaData &sema_data;
        std::string &output;
    };

    int lhs(const CodegenInfo &info, int ast_node) {
        return info.parser_data.nodes[ast_node].left;
    }

    int rhs(const CodegenInfo &info, int ast_node) {
        return info.parser_data.nodes[ast_node].right;
    }

    int int_value(const CodegenInfo &info, int ast_node) {
        return info.tokens_data.int_values[info.tokens_data.tokens_info[info.parser_data.nodes[ast_node].token_ref]];
    }

    std::string_view name(const CodegenInfo &info, int ast_node) {
        return info.tokens_data.identifiers[info.tokens_data.tokens_info[info.parser_data.nodes[ast_node].token_ref]];
    }

    std::span<const int> children(const CodegenInfo &info, int ast_node) {
        return {info.parser_data.children.begin() + lhs(info, ast_node), info.parser_data.children.begin() + rhs(info, ast_node)};
    }



    std::string_view ir_type(dsl::ASTNodeType ast_node_type) {
        static const std::unordered_map<dsl::ASTNodeType, std::string_view> ir_types = {
            {dsl::ASTNodeType::IntType, "i32"},
            {dsl::ASTNodeType::IntLiteral, "i32"},
        };
        auto type = ir_types.find(ast_node_type);
        if (type != ir_types.end()) {
            // TODO do not make a copy
            // probably just make a table of the types and return index of the type in that table
            return type->second;
        }
        return {};
    }

    void add_line(CodegenInfo &info, const std::string_view& text, int indent) {
        info.output.append(indent, '\t');
        info.output.append(text);
        info.output.push_back('\n');
    }

    bool codegen_expression(CodegenInfo &info, int ast_node, int indent) {

    }

    bool codegen_return(CodegenInfo &info, int ast_node, int indent) {
        switch (info.parser_data.types[info.parser_data.nodes[ast_node].left]) {
            case dsl::ASTNodeType::IntLiteral: {
                info.output.append(indent, '\t');
                info.output.append("ret i32 ");
                info.output.append(std::to_string(int_value(info, lhs(info, ast_node))));
                info.output.push_back('\n');
                return true;
            }
            case dsl::ASTNodeType::Identifier: {

                // TODO implement
                return false;
            }
            default: return false;
        }
    }

    bool codegen_block(CodegenInfo &info, int ast_node, int indent) {
        for (int block_item : children(info, ast_node)) {
            switch (info.parser_data.types[block_item]) {
                case dsl::ASTNodeType::Return: {
                    codegen_return(info, block_item, indent);
                    return true;
                }
                case dsl::ASTNodeType::Declaration: {
                    // TODO implement
                    return false;
                }
                default: {
                    return false;
                }

            }
        }
        return true;
    }

    bool codegen_function(CodegenInfo &info, int ast_node, int indent) {
        // TODO later code assumes 0 1 2 are indexes for type, id, and block
        // if it's not it just breaks.
        // I probably should make parser make sure this assumption is true

        // TODO redesign this before it grows

        info.output.append("define ");
        // TODO remove one of asserts after i check both of those work
        // TODO make ast_is_type function after int won't be the only type
        // TODO rewrite this into loop after the parameters are done. it's hardcoded to have only type and the block as children

        auto& ast = info.parser_data;
        assert(ast.types[ast.children[lhs(info, ast_node)]] == dsl::ASTNodeType::IntType);
        info.output.append(ir_type(ast.types[ast.children[lhs(info, ast_node)]]));
        info.output.append(" @");
        info.output.append(name(info, ast_node));
        info.output.append("() {\n");
        children(info, ast_node)[1];
        codegen_block(info, children(info, ast_node)[1], indent + 1);
        info.output.append("}\n");
        return true;
    }

}

bool dsl::codegen(TokensData &tokens_data, ParserData &parser_data, SemaData &sema_data, CodegenData &codegen_data, std::string &output) {
    assert(parser_data.types[0] == ASTNodeType::Program);
    CodegenInfo info(tokens_data, parser_data, sema_data, output);
    auto& ast = info.parser_data;
    for (int function : children(info, 0)) {
        if (ast.types[function] == ASTNodeType::Function)
            codegen_function(info, function, 0);
        else {
            // TODO exception
            return false;
        }
    }
    return true;
}
