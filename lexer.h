#ifndef DSL_LEXER_H
#define DSL_LEXER_H
#include <string_view>
#include <string>
#include <vector>
#include <utility>
#include <map>
#include <unordered_map>
#include <stdint.h>

namespace dsl {

    enum class TokenType : uint8_t {
        // Operators
        //
        // Arithmetic
        Plus,
        OperatorsBegin = Plus,
        Minus,
        Star, // multiplication
        Division,
        Modulo,
        PlusPlus,
        MinusMinus,
        // Relational
        Equals,
        NotEquals,
        LessThan,
        GreaterThan,
        LessThanEquals,
        GreaterThanEquals,
        // Logical
        Not,
        And,
        Or,
        // Bitwise
        BitwiseNot,
        Ampersand, // bitwise and
        BitwiseOr,
        BitwiseXor,
        BitwiseLeftShift,
        BitwiseRightShift,
        // Assignment
        Assign,
        AssignPlus,
        AssignMinus,
        AssignMultiplication,
        AssignDivision,
        AssignModulo,
        AssignBitwiseAnd,
        AssignBitwiseOr,
        AssignBitwiseXor,
        AssignBitwiseLeftShift,
        AssignBitwiseRightShift,
        // Member/pointer
        StructureDereference, // ->
        StructureReference, // .
        // Other
        QuestionMark, // ternary
        Colon,
        OperatorsEnd = Colon,

        // Separators/Punctuators
        Comma,
        SeparatorsBegin = Comma,
        Semicolon,
        ParenthesisOpen,
        ParenthesisClose,
        BracketOpen,
        BracketClose,
        BraceOpen,
        BraceClose,
        SeparatorsEnd = BraceClose,

        // Keywords
        SignedKeyword,
        KeywordsBegin = SignedKeyword,
        UnsignedKeyword,
        ConstKeyword,
        ExternKeyword,
        InlineKeyword,
        StaticKeyword,
        VolatileKeyword,
        AutoKeyword,
        RegisterKeyword,

        TrueKeyword, // technically C23 but I like it
        FalseKeyword,
        NullptrKeyword,

        VoidKeyword,
        TypesStart = VoidKeyword,
        BooleanKeyword,
        IntKeyword,
        ShortKeyword,
        LongKeyword,
        FloatKeyword,
        DoubleKeyword,
        CharKeyword,
        TypesEnd = CharKeyword,

        ForKeyword,
        WhileKeyword,
        DoKeyword,
        IfKeyword,
        ElseKeyword,
        SwitchKeyword,
        CaseKeyword,
        DefaultKeyword,
        BreakKeyword,
        ContinueKeyword,
        GotoKeyword,

        StructKeyword,
        EnumKeyword,
        UnionKeyword,

        SizeofKeyword,
        TypedefKeyword,

        ReturnKeyword,
        KeywordsEnd = ReturnKeyword,

        // Literal
        IntLiteral,
        LiteralsBegin = IntLiteral,
        FloatLiteral,
        CharLiteral,
        StringLiteral,
        LiteralsEnd = StringLiteral,

        // Identifier
        Identifier,

        // Eof
        Eof,
    };
    static_assert(static_cast<int>(TokenType::OperatorsBegin) == 0);
    static_assert(static_cast<int>(TokenType::OperatorsEnd)+1 == static_cast<int>(TokenType::SeparatorsBegin));
    static_assert(static_cast<int>(TokenType::SeparatorsEnd)+1 == static_cast<int>(TokenType::KeywordsBegin));
    static_assert(static_cast<int>(TokenType::KeywordsEnd)+1 == static_cast<int>(TokenType::LiteralsBegin));
    static_assert(static_cast<int>(TokenType::LiteralsEnd)+1 == static_cast<int>(TokenType::Identifier));
    static_assert(static_cast<int>(TokenType::Identifier)+1 == static_cast<int>(TokenType::Eof));


    struct TokensData {
        std::vector<TokenType> tokens;
        std::vector<int> tokens_info;
        std::unordered_map<std::string_view, int> identifier_id;
        std::vector<std::string_view> identifiers;
        std::vector<int> int_values;
        std::vector<float> float_values;
        std::vector<char> char_values;
        std::vector<std::string> string_values;

    };

    int token_position(TokensData &tokens_data, int token_id, const std::string &text);


    bool lex(const std::string &file_text, TokensData &tokens_data);


}
#endif //DSL_LEXER_H
