#include "codegen.h"
#include <cassert>
#include <span>
#include <unistd.h>


namespace {
    struct CodegenInfo {
        const dsl::TokensData &tokens_data;
        const dsl::ParserData &parser_data;
        const dsl::SemaData &sema_data;
        std::string &output;
        std::string top_item;
        // TODO make a scratch stack for binary ops
        // std::string cache;
        int current_temp = 0;
        int current_label = 0;
        std::string top_label;
        std::vector<int> loops_stack;
        int current_function = 0;
        bool loop_short_circuit = false;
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
        return info.sema_data.id[ast_node];
    }

    dsl::SemaType identifier_sema_type(const CodegenInfo &info, int ast_node) {
        return info.sema_data.types[ast_node];
    }

    dsl::SemaType op_sema_type(const CodegenInfo &info, int ast_node) {
        return info.sema_data.types[ast_node];
    }

    bool is_signed(const CodegenInfo &info, int ast_node) {
        // TODO implement after sema is done
        // only integers (signed) so far
        return true;
    }

    std::string_view ir_type(dsl::SemaType ast_node_type) {
        static const std::unordered_map<dsl::SemaType, std::string_view> ir_types = {
            {dsl::SemaType::Int32, "i32"},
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
        if ((static_cast<int>(info.parser_data.types[ast_node]) >= static_cast<int>(dsl::ASTNodeType::BinaryOpBegin) &&
            static_cast<int>(info.parser_data.types[ast_node]) <= static_cast<int>(dsl::ASTNodeType::BinaryOpEnd)) ||
            (static_cast<int>(info.parser_data.types[ast_node]) >= static_cast<int>(dsl::ASTNodeType::UnaryOpBegin) &&
            static_cast<int>(info.parser_data.types[ast_node]) <= static_cast<int>(dsl::ASTNodeType::UnaryOpEnd))) {
            return ir_type(op_sema_type(info, ast_node));
            }
        return ir_type(info.sema_data.types[ast_node]);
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

    bool codegen_label(CodegenInfo &info, const std::string &label) {
        info.output.append(label+":\n");
        info.top_label = label;
        return true;
    }

    bool int_to_bool(CodegenInfo &info, int indent) {
        info.output.append(indent, '\t');
        info.output.append("%t");
        info.output.append(std::to_string(info.current_temp));
        info.output.append(" = icmp ne ");
        // TODO not sure if this is right but it's int only subset right now
        // i32 hardcode for now to stop guessing if the node is int
        // info.output.append(ir_type(info, ast_node));
        info.output.append("i32");
        info.output.append(" ");
        info.output.append(info.top_item);
        info.output.append(", 0\n");
        save_top_item(info);
        return true;
    }

    bool bool_to_int(CodegenInfo &info, int indent) {
        info.output.append(indent, '\t');
        info.output.append("%t");
        info.output.append(std::to_string(info.current_temp));
        info.output.append(" = zext i1 ");
        info.output.append(info.top_item);
        info.output.append(" to i32\n");
        save_top_item(info);
        return true;
    }

    bool codegen_unary(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        ret &= codegen_expression(info, lhs(info, ast_node), indent);

        if (info.parser_data.types[ast_node] == dsl::ASTNodeType::UnaryPlus) {
            return ret;
        }

        switch (info.parser_data.types[ast_node]) {
            case dsl::ASTNodeType::UnaryMinus: {
                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp));
                info.output.append(" = sub ");
                // info.output.append("nsw ");
                info.output.append(ir_type(info, ast_node));
                info.output.append(" 0, ");
                info.output.append(info.top_item);
                info.output.append("\n");
                break;
            }
            case dsl::ASTNodeType::Not: {
                ret &= int_to_bool(info, indent);
                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp));
                info.output.append(" = xor i1 ");
                info.output.append(info.top_item);
                info.output.append(", true\n");

                save_top_item(info);

                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp));
                info.output.append(" = zext i1 ");
                info.output.append(info.top_item);
                info.output.append(" to ");
                info.output.append(ir_type(info, ast_node));
                info.output.append("\n");
                break;

            }
            case dsl::ASTNodeType::BitwiseNot: {
                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp));
                info.output.append(" = xor ");
                info.output.append(ir_type(info, ast_node));
                info.output.append(" ");
                info.output.append(info.top_item);
                info.output.append(", -1\n");
                break;
            }
            case dsl::ASTNodeType::PrefixPlusPlus:
            case dsl::ASTNodeType::PrefixMinusMinus:
            case dsl::ASTNodeType::PostfixPlusPlus:
            case dsl::ASTNodeType::PostfixMinusMinus: { return false; }
            default: return false;
        }
        save_top_item(info);
        return ret;
    }

    bool codegen_binary(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        ret &= codegen_expression(info, lhs(info, ast_node), indent);
        // TODO fix the string allocation
        std::string cache = info.top_item;
        ret &= codegen_expression(info, rhs(info, ast_node), indent);
        info.output.append(indent, '\t');
        info.output.append("%t");
        info.output.append(std::to_string(info.current_temp));
        switch (info.parser_data.types[ast_node]) {
            case dsl::ASTNodeType::Multiplication: {
                info.output.append(" = mul ");
                if (is_signed(info, ast_node)) {
                    info.output.append("nsw ");
                }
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
            case dsl::ASTNodeType::BinaryPlus: {
                info.output.append(" = add ");
                if (is_signed(info, ast_node)) {
                    info.output.append("nsw ");
                }
                break;
            }
            case dsl::ASTNodeType::BinaryMinus: {
                info.output.append(" = sub ");
                if (is_signed(info, ast_node)) {
                    info.output.append("nsw ");
                }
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
            default: return false;
        }
        info.output.append(ir_type(info, ast_node));
        info.output.append(" ");
        info.output.append(cache);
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
                // in C compare operators return i32
                // all optimisations happen at -02 level
                info.output.append(indent, '\t');
                info.output.append("%t");
                info.output.append(std::to_string(info.current_temp + 1));
                info.output.append(" = zext i1 %t");
                info.output.append(std::to_string(info.current_temp++));
                info.output.append(" to i32\n");
            }
            default: {}
        }
        save_top_item(info);
        return ret;
    }

    bool codegen_logical(CodegenInfo &info, int ast_node, int indent) {
        int label = info.current_label++;
        bool ret = true;
        auto node_type = info.parser_data.types[ast_node];
        // TODO fix another string generation here
        std::string phi;
        ret &= codegen_expression(info, lhs(info, ast_node), indent);
        switch (node_type) {
            case dsl::ASTNodeType::And: {
                phi = "phi i1 [ false, %" + info.top_label + "], [ ";
                break;
            }
            case dsl::ASTNodeType::Or: {
                phi = "phi i1 [ true, %" + info.top_label + "], [ ";
                break;
            }
        }

        ret &= int_to_bool(info, indent);

        info.output.append(indent, '\t');
        info.output.append("br i1 ");
        info.output.append(info.top_item);

        switch (node_type) {
            case dsl::ASTNodeType::And: {
                info.output.append(", label %and_rhs" + std::to_string(label) + ", label %and_exit" + std::to_string(label) + "\n");

                ret &= codegen_label(info, "and_rhs" + std::to_string(label));
                break;
            }
            case dsl::ASTNodeType::Or: {
                info.output.append(", label %or_exit" + std::to_string(label) + ", label %or_rhs" + std::to_string(label) + "\n");

                ret &= codegen_label(info, "or_rhs" + std::to_string(label));
                break;
            }
        }

        ret &= codegen_expression(info, rhs(info, ast_node), indent);
        int_to_bool(info, indent);

        info.output.append(indent, '\t');

        switch (node_type) {
            case dsl::ASTNodeType::And: {
                info.output.append("br label %and_exit" + std::to_string(label) + "\n");
                break;
            }
            case dsl::ASTNodeType::Or: {
                info.output.append("br label %or_exit" + std::to_string(label) + "\n");
                break;
            }
        }

        std::string prev_label = info.top_label;

        switch (node_type) {
            case dsl::ASTNodeType::And: {
                ret &= codegen_label(info, "and_exit" + std::to_string(label));
                break;
            }
            case dsl::ASTNodeType::Or: {
                ret &= codegen_label(info, "or_exit" + std::to_string(label));
                break;
            }
        }

        info.output.append(indent, '\t');
        info.output.append("%t" + std::to_string(info.current_temp) + " = ");
        info.output.append(phi);
        info.output.append(info.top_item);
        info.output.append(", %" + prev_label + " ]\n");
        save_top_item(info);

        bool_to_int(info, indent);

        return ret;

    }

    bool codegen_assignment(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        ret &= codegen_expression(info, rhs(info, ast_node), indent);
        std::string top_item = info.top_item;
        // ret &= codegen_expression(info, lhs(info, ast_node), indent);

        info.output.append(indent, '\t');
        info.output.append("store ");
        info.output.append(ir_type(info, rhs(info, ast_node)));
        info.output.append(" ");
        info.output.append(top_item);
        info.output.append(", ptr %");
        info.output.append(name(info, lhs(info, ast_node)));
        info.output.append(".");
        info.output.append(std::to_string(identifier_sema_id(info, lhs(info, ast_node))));
        info.output.append(", align 4\n");

        return ret;

    }

    bool codegen_expression(CodegenInfo &info, int ast_node, int indent) {
        int ret = true;
        if (ast_node == dsl::parse_return_code(dsl::ParseReturnCode::EmptyNode)) {
            // empty node
            return true;
        }
        switch (info.parser_data.types[ast_node]) {

            case dsl::ASTNodeType::IntLiteral: {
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
            case dsl::ASTNodeType::FunctionCall: {
                info.output.append(indent, '\t');
                info.output.append("%t" + std::to_string(info.current_temp) + " = call ");
                info.output.append(ir_type(info, ast_node));
                info.output.append(" @");
                info.output.append(name(info, ast_node));
                info.output.append("(");
                info.output.append(")\n");
                save_top_item(info);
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
            {
                return codegen_binary(info, ast_node, indent);
            }
            case dsl::ASTNodeType::And:
            case dsl::ASTNodeType::Or:
            {
                return codegen_logical(info, ast_node, indent);
            }
            case dsl::ASTNodeType::UnaryPlus: {
                return codegen_expression(info,lhs(info, ast_node), indent);
            }
            case dsl::ASTNodeType::UnaryMinus:
            case dsl::ASTNodeType::Not:
            case dsl::ASTNodeType::BitwiseNot:
            case dsl::ASTNodeType::PrefixPlusPlus:
            case dsl::ASTNodeType::PrefixMinusMinus:
            case dsl::ASTNodeType::PostfixPlusPlus:
            case dsl::ASTNodeType::PostfixMinusMinus: {
                return codegen_unary(info, ast_node, indent);
            }
            case dsl::ASTNodeType::Assignment: {
                return codegen_assignment(info, ast_node, indent);
            }
            // TODO other expressions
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

    bool codegen_statement(CodegenInfo &info, int ast_node, int indent);

    bool codegen_if(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        auto if_children = children(info, ast_node);
        int label = info.current_label++;
        ret &= codegen_expression(info, if_children[0], indent);
        ret &= int_to_bool(info, indent);

        info.output.append(indent, '\t');
        info.output.append("br i1 ");
        info.output.append(info.top_item);
        info.output.append(", label %if_body" + std::to_string(label) + ", label %if_else" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "if_body" + std::to_string(label));

        ret &= codegen_statement(info, if_children[1], indent);
        bool if_block_loop_short_circuit = info.loop_short_circuit;
        info.loop_short_circuit = false;

        info.output.append(indent, '\t');
        info.output.append("br label %if_exit" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "if_else" + std::to_string(label));

        if (if_children.size() > 2) {
            ret &= codegen_statement(info, if_children[2], indent);
        }
        info.loop_short_circuit &= if_block_loop_short_circuit;

        info.output.append(indent, '\t');
        info.output.append("br label %if_exit" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "if_exit" + std::to_string(label));

        return ret;

    }

    bool codegen_declaration(CodegenInfo &info, int ast_node, int indent);

    bool codegen_loop(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        int condition_node, body_node;
        int declaration_node = -1, post_body_node = -1;
        switch (ast_type(info, ast_node)) {
            case dsl::ASTNodeType::While: {
                condition_node = lhs(info, ast_node);
                body_node = rhs(info, ast_node);
                break;
            }
            case dsl::ASTNodeType::For: {
                auto for_children = children(info, ast_node);
                declaration_node = for_children[0];
                condition_node = for_children[1];
                post_body_node = for_children[2];
                body_node = for_children[3];
                break;
            }
            default: return false;
        }

        if (declaration_node != -1 && ast_type(info, declaration_node) == dsl::ASTNodeType::Declaration) {
            ret &= codegen_declaration(info, declaration_node, indent);
        }
        else {
            ret &= codegen_expression(info, declaration_node, indent);
        }

        int label = info.current_label++;
        info.loops_stack.push_back(label);

        info.output.append(indent, '\t');
        info.output.append("br label %loop_cond" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "loop_cond" + std::to_string(label));

        ret &= codegen_expression(info, condition_node, indent);

        if (condition_node != -1) {
            ret &= int_to_bool(info, indent);
            info.output.append(indent, '\t');
            info.output.append("br i1 ");
            info.output.append(info.top_item);
            info.output.append(", label %loop_body" + std::to_string(label) + ", label %loop_exit" + std::to_string(label) + "\n");
        }
        else {
            info.output.append(indent, '\t');
            info.output.append("br label %loop_body" + std::to_string(label) + "\n");
        }



        ret &= codegen_label(info, "loop_body" + std::to_string(label));

        ret &= codegen_statement(info, body_node, indent);

        info.output.append(indent, '\t');
        info.output.append("br label %loop_post_body" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "loop_post_body" + std::to_string(label));

        ret &= codegen_expression(info, post_body_node, indent);

        info.output.append(indent, '\t');
        info.output.append("br label %loop_cond" + std::to_string(label) + "\n");

        ret &= codegen_label(info, "loop_exit" + std::to_string(label));

        info.loops_stack.pop_back();
        info.loop_short_circuit = false;


        return ret;

    }

    bool codegen_block(CodegenInfo &info, int ast_node, int indent);

    bool codegen_statement(CodegenInfo &info, int ast_node, int indent) {
        if (ast_node == -1) {
            // empty statement
            return true;
        }
        switch (ast_type(info, ast_node)) {
            case dsl::ASTNodeType::Return: {
                return codegen_return(info, ast_node, indent);
            }
            case dsl::ASTNodeType::If: {
                return codegen_if(info, ast_node, indent);
            }
            case dsl::ASTNodeType::Block: {
                return codegen_block(info, ast_node, indent);
            }
            case dsl::ASTNodeType::While:
            case dsl::ASTNodeType::For: {
                return codegen_loop(info, ast_node, indent);
            }
            case dsl::ASTNodeType::Break: {
                info.loop_short_circuit = true;
                info.output.append(indent, '\t');
                info.output.append("br label %loop_exit" + std::to_string(info.loops_stack.back()) + "\n");
                return true;

            }
            case dsl::ASTNodeType::Continue: {
                info.loop_short_circuit = true;
                info.output.append(indent, '\t');
                info.output.append("br label %loop_cond" + std::to_string(info.loops_stack.back()) + "\n");
                return true;
            }

            default: return codegen_expression(info, ast_node, indent);
        }
    }

    bool codegen_declaration(CodegenInfo &info, int ast_node, int indent) {
        bool ret = true;
        if (rhs(info, ast_node) != -1) {
            ret &= codegen_expression(info, rhs(info, ast_node), indent);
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
        }
        return ret;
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
            if (info.loop_short_circuit) {
                break;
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
        // TODO rewrite this into loop after the parameters are done. it's hardcoded to have only type and the block as children

        auto& ast = info.parser_data;
        assert(ast.types[ast.children[lhs(info, ast_node)]] == dsl::ASTNodeType::IntType);
        info.output.append(ir_type(info.sema_data.types[ast.children[lhs(info, ast_node)]]));
        info.output.append(" @");
        info.output.append(name(info, ast_node));
        info.output.append("() {\n");
        // children(info, ast_node)[1];
        codegen_label(info, std::string("func_entry_") + std::string(name(info, ast_node)));
        bool ret = true;

        for (int i = info.sema_data.function_info[info.current_function].left; i < info.sema_data.function_info[info.current_function].right; ++i) {
            for (int id = info.sema_data.function_id_info[i].from; id < info.sema_data.function_id_info[i].to; ++id) {
                info.output.append(indent+1, '\t');
                info.output.append("%");
                info.output.append(info.tokens_data.identifiers[info.sema_data.function_id_info[i].intern]);
                info.output.append(".");
                info.output.append(std::to_string(id));
                info.output.append(" = alloca ");
                info.output.append("i32");
                info.output.append(", align 4\n");
            }
        }

        info.current_function++;

        ret &= codegen_block(info, children(info, ast_node)[1], indent + 1);
        info.output.append("}\n\n");
        return ret;
    }

}

bool dsl::codegen(TokensData &tokens_data, ParserData &parser_data, SemaData &sema_data, CodegenData &codegen_data, std::string &output) {
    const int program_node = 0;
    assert(parser_data.types[program_node] == ASTNodeType::Program);
    CodegenInfo info(tokens_data, parser_data, sema_data, output);
    bool ret = true;
    for (int function : children(info, program_node)) {
        if (parser_data.types[function] == ASTNodeType::Function)
            ret &= codegen_function(info, function, 0);
        else {
            // TODO exception
            return false;
        }
    }
    return true;
}
