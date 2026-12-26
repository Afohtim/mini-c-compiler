#include "codegen.h"
#include <cassert>
#include <span>


namespace {
    struct CodegenInfo {
        const dsl::TokensData &tokens_data;
        const dsl::ParserData &parser_data;
        const dsl::SemaData &sema_data;
        std::string &output;
        std::string top_item;
        std::string cache;
        int current_temp = 0;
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

    dsl::ASTNodeType ast_type(const CodegenInfo &info, int ast_node) {
        return info.parser_data.types[ast_node];
    }

    int identifier_sema_id(const CodegenInfo &info, int ast_node) {
        // TODO implement after sema is done
        return 0;
    }

    dsl::ASTNodeType identifier_sema_type(const CodegenInfo &info, int ast_node) {
        // TODO implement after sema is done
        return dsl::ASTNodeType::IntLiteral;
    }

    dsl::ASTNodeType binary_op_sema_type(const CodegenInfo &info, int ast_node) {
        // TODO implement after sema is done
        return dsl::ASTNodeType::IntLiteral;
    }

    bool is_signed(const CodegenInfo &info, int ast_node) {
        // TODO implement after sema is done
        // only integers (signed) so far
        return true;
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

    std::string_view ir_type(const CodegenInfo &info, int ast_node) {
        if (info.parser_data.types[ast_node] == dsl::ASTNodeType::Identifier) {
            return ir_type(identifier_sema_type(info, ast_node));
        }
        if (static_cast<int>(info.parser_data.types[ast_node]) >= static_cast<int>(dsl::ASTNodeType::BinaryOpBegin) &&
            static_cast<int>(info.parser_data.types[ast_node]) <= static_cast<int>(dsl::ASTNodeType::BinaryOpEnd)) {
            return ir_type(binary_op_sema_type(info, ast_node));
        }
        return ir_type(info.parser_data.types[ast_node]);
    }

    void save_top_item(CodegenInfo &info) {
        info.top_item.clear();
        info.top_item.append("%t");
        info.top_item.append(std::to_string(info.current_temp++));
    }

    void add_line(CodegenInfo &info, const std::string_view& text, int indent) {
        info.output.append(indent, '\t');
        info.output.append(text);
        info.output.push_back('\n');
    }
    bool codegen_expression(CodegenInfo &info, int ast_node, int indent);

    bool codegen_binary_children(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        ret &= codegen_expression(info, lhs(info, ast_node), indent);
        info.cache = info.top_item;
        ret &= codegen_expression(info, rhs(info, ast_node), indent);
        return ret;
    }

    bool codegen_binary(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        ret &= codegen_binary_children(info, ast_node, indent);
        info.output.append(indent, '\t');
        info.output.append("%t");
        info.output.append(std::to_string(info.current_temp));
        switch (info.parser_data.types[ast_node]) {
            case dsl::ASTNodeType::Multiplication: {
                info.output.append(" = mul ");
                break;
            }
            case dsl::ASTNodeType::Division: {
                info.output.append(" = sdiv ");
                break;
            }
            case dsl::ASTNodeType::Modulo: {
                info.output.append(" = srem ");
                break;
            }
            case dsl::ASTNodeType::Plus: {
                info.output.append(" = add ");
                break;
            }
            case dsl::ASTNodeType::Minus: {
                info.output.append(" = sub ");
                break;
            }
            case dsl::ASTNodeType::BitwiseLeftShift: {
                info.output.append(" = shl ");
                break;
            }
            case dsl::ASTNodeType::BitwiseRightShift: {
                info.output.append(" = ashr ");
                break;
            }
            case dsl::ASTNodeType::GreaterThan: {
                if (is_signed(info, ast_node)) {
                    info.output.append(" = icmp sgt ");
                }
                else {
                    info.output.append(" = icmp ugt ");
                }
                break;
            }
            case dsl::ASTNodeType::LessThan: {
                if (is_signed(info, ast_node)) {
                    info.output.append(" = icmp slt ");
                }
                else {
                    info.output.append(" = icmp ult ");
                }
                break;
            }
            case dsl::ASTNodeType::GreaterThanEquals: {
                if (is_signed(info, ast_node)) {
                    info.output.append(" = icmp sge ");
                }
                else {
                    info.output.append(" = icmp uge ");
                }
                break;
            }
            case dsl::ASTNodeType::LessThanEquals: {
                if (is_signed(info, ast_node)) {
                    info.output.append(" = icmp sle ");
                }
                else {
                    info.output.append(" = icmp ule ");
                }
                break;
            }
            case dsl::ASTNodeType::Equals: {
                info.output.append(" = icmp eq ");
                break;
            }
            case dsl::ASTNodeType::NotEquals: {
                info.output.append(" = icmp ne ");
                break;
            }
            case dsl::ASTNodeType::BitwiseAnd: {
                info.output.append(" = and ");
                break;
            }
            case dsl::ASTNodeType::BitwiseXor: {
                info.output.append(" = xor ");
                break;
            }
            case dsl::ASTNodeType::BitwiseOr: {
                info.output.append(" = or ");
                break;
            }
            case dsl::ASTNodeType::And: {
                return false;
                break;
            }
            case dsl::ASTNodeType::Or: {
                return false;
                break;
            }
            default: return false;
        }
        info.output.append(ir_type(info, ast_node));
        info.output.append(" ");
        info.output.append(info.cache);
        info.output.append(", ");
        info.output.append(info.top_item);
        info.output.append("\n");

        switch (info.parser_data.types[ast_node]) {
            case dsl::ASTNodeType::GreaterThan:
            case dsl::ASTNodeType::LessThan:
            case dsl::ASTNodeType::GreaterThanEquals:
            case dsl::ASTNodeType::LessThanEquals:
            case dsl::ASTNodeType::Equals:
            case dsl::ASTNodeType::NotEquals: {
                if (binary_op_sema_type(info, ast_node) != dsl::ASTNodeType::BoolType) {
                    info.output.append(indent, '\t');
                    info.output.append("%t");
                    info.output.append(std::to_string(info.current_temp + 1));
                    info.output.append(" = zext i1 %t");
                    info.output.append(std::to_string(info.current_temp++));
                    info.output.append(" to ");
                    info.output.append(ir_type(info, ast_node));
                    info.output.append("\n");
                }
            }
            default: {}
        }
        save_top_item(info);
        return ret;
    }

    bool codegen_expression(CodegenInfo &info, int ast_node, int indent) {
        int ret = true;
        switch (info.parser_data.types[ast_node]) {

            case dsl::ASTNodeType::IntLiteral : {
                info.top_item = std::to_string(int_value(info, ast_node));
                return ret;
            }
            case dsl::ASTNodeType::Identifier: {
                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp));
                info.output.append(" = load ");
                info.output.append(ir_type(info, ast_node));
                info.output.append(", ptr ");

                info.output.append("%");
                info.output.append(name(info, ast_node));
                info.output.append(".");
                info.output.append(std::to_string(identifier_sema_id(info, ast_node)));
                info.output.append(", align 4\n");


                save_top_item(info);
                return ret;
            }
            case dsl::ASTNodeType::Multiplication:
            case dsl::ASTNodeType::Division:
            case dsl::ASTNodeType::Modulo:
            case dsl::ASTNodeType::Plus:
            case dsl::ASTNodeType::Minus:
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
                return codegen_binary(info, ast_node, indent);
            }
            // TODO other   expressions
            default: return false;
        }
    }

    bool codegen_return(CodegenInfo &info, int ast_node, int indent) {

        bool ret = codegen_expression(info, lhs(info, ast_node), indent);
        info.output.append(indent, '\t');
        info.output.append("ret i32 ");
        info.output.append(info.top_item);
        info.output.push_back('\n');

        return ret;
    }

    bool codegen_statement(CodegenInfo &info, int ast_node, int indent) {
        switch (ast_type(info, ast_node)) {
            case dsl::ASTNodeType::Return: {
                return codegen_return(info, ast_node, indent);
            }

            default: return false;
        }
    }

    bool codegen_declaration(CodegenInfo &info, int ast_node, int indent) {
        info.output.append(indent, '\t');
        info.output.append("%");
        info.output.append(name(info, ast_node));
        info.output.append(".");
        info.output.append(std::to_string(identifier_sema_id(info, ast_node)));
        info.output.append(" = alloca ");
        info.output.append(ir_type(info, lhs(info, ast_node)));
        info.output.append(", align 4\n");
        bool return_val = true;
        if (rhs(info, ast_node) != -1) {
            return_val &= codegen_expression(info, rhs(info, ast_node), indent);
        }

        info.output.append(indent, '\t');
        info.output.append("store ");
        info.output.append(ir_type(info, lhs(info, ast_node)));
        info.output.append(" ");
        info.output.append(info.top_item);
        info.output.append(", ptr %");
        info.output.append(name(info, ast_node));
        info.output.append(".");
        info.output.append(std::to_string(identifier_sema_id(info, ast_node)));
        info.output.append(", align 4\n");






        return return_val;





    }

    bool codegen_block(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        for (int block_item : children(info, ast_node)) {
            if (ast_type(info, block_item) == dsl::ASTNodeType::Declaration) {
                ret &= codegen_declaration(info, block_item, indent);
            }
            else {
                ret &= codegen_statement(info, block_item, indent);
            }
        }
        return ret;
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
