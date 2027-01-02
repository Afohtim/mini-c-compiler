#ifndef DSL_PARSER_H
#define DSL_PARSER_H
#include <vector>
#include "lexer.h"
#include <stdint.h>




namespace dsl {
    enum class ASTNodeType : uint8_t {
        Program,
        Function,
        Block,
        Declaration,
        Assignment,
        Return,
        If,
        While,
        For,
        Break,
        Continue,

        // Binary
        Multiplication,
        BinaryOpBegin=Multiplication,
        Division,
        Modulo,

        BinaryPlus,
        BinaryMinus,

        BitwiseLeftShift,
        BitwiseRightShift,

        LessThan,
        GreaterThan,
        LessThanEquals,
        GreaterThanEquals,

        Equals,
        NotEquals,

        BitwiseAnd,
        BitwiseXor,
        BitwiseOr,

        And,
        Or,
        BinaryOpEnd = Or,
        // Unary

        UnaryPlus,
        UnaryOpBegin=UnaryPlus,
        UnaryMinus,
        Not,
        BitwiseNot,
        PrefixPlusPlus,
        PrefixMinusMinus,
        PostfixPlusPlus,
        PostfixMinusMinus,
        FunctionCall,
        UnaryOpEnd=FunctionCall,

        // Primary
        Identifier,
        IntLiteral,
        IntType,
        BoolType,
    };

    enum class ParseReturnCode : uint8_t {
        EmptyNode = 1,
        WrongToken,
    };

    struct ASTNode {
        int token_ref;
        int left = -1;
        int right = -1;
    };

    struct ParserData {
        std::vector<ASTNode> nodes;
        std::vector<int> children;
        std::vector<int> parent;
        std::vector<ASTNodeType> types;
        std::vector<int> scratch_stack;
    };
    int parse_return_code(ParseReturnCode code);
    int ast_get_child(const ParserData &data, int parent, int child_id);
    std::string_view primary_data(const ParserData &data, const TokensData &tokens_data, int node);

    bool parse(const TokensData &tokens_data, ParserData &parser_data);
}


#endif //DSL_PARSER_H