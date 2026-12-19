#include "dsl.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>


namespace {
    struct LexInfo {
        const std::string &text;
        unsigned int current_text_position = 0;
        char current_character = '\0';

        LexInfo(const std::string &file_text) : text(file_text) {
            if (!text.empty()) {
                current_character = text[0];
            }
        }
    };

    char lookahead(const LexInfo &info, unsigned int amount = 1) {
        if (info.current_text_position + amount >= info.text.length()) {
            return '\0';
        }
        return info.text[info.current_text_position + amount];
    }

    char advance(LexInfo &info, unsigned int amount = 1) {
        if ((info.current_text_position + amount) >= info.text.length()) {
            info.current_text_position = info.text.length();
            info.current_character = '\0';
            return '\0';
        }
        info.current_text_position += amount;
        info.current_character = info.text[info.current_text_position];

        return info.current_character;
    }

    bool is_letter(const char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    bool is_digit(const char c) {
        return (c >= '0' && c <= '9');
    }

    bool is_whitespace(char c) {
        return (c == ' ' || c == '\t' || c == '\n' || c == '\r');
    }

    void create_keyword_identifier(dsl::TokensInfo &tokens_info, const std::string_view &lexeme, unsigned int position) {
        static const std::unordered_map<std::string_view, dsl::TokenType> keywords = {
            {"signed", dsl::TokenType::SignedKeyword},
            {"unsigned", dsl::TokenType::UnsignedKeyword},
            {"const", dsl::TokenType::ConstKeyword},
            {"extern", dsl::TokenType::ExternKeyword},
            {"inline", dsl::TokenType::InlineKeyword},
            {"static", dsl::TokenType::StaticKeyword},
            {"volatile", dsl::TokenType::VolatileKeyword},
            {"auto", dsl::TokenType::AutoKeyword},
            {"register", dsl::TokenType::RegisterKeyword},
            {"true", dsl::TokenType::TrueKeyword},
            {"false", dsl::TokenType::FalseKeyword},
            {"nullptr", dsl::TokenType::NullptrKeyword},
            {"void", dsl::TokenType::VoidKeyword},
            {"bool", dsl::TokenType::BooleanKeyword},
            {"int", dsl::TokenType::IntKeyword},
            {"short", dsl::TokenType::ShortKeyword},
            {"long", dsl::TokenType::LongKeyword},
            {"float", dsl::TokenType::FloatKeyword},
            {"double", dsl::TokenType::DoubleKeyword},
            {"char", dsl::TokenType::CharKeyword},
            {"for", dsl::TokenType::ForKeyword},
            {"while", dsl::TokenType::WhileKeyword},
            {"do", dsl::TokenType::DoKeyword},
            {"if", dsl::TokenType::IfKeyword},
            {"else", dsl::TokenType::ElseKeyword},
            {"switch", dsl::TokenType::SwitchKeyword},
            {"case", dsl::TokenType::CaseKeyword},
            {"default", dsl::TokenType::DefaultKeyword},
            {"break", dsl::TokenType::BreakKeyword},
            {"continue", dsl::TokenType::ContinueKeyword},
            {"goto", dsl::TokenType::GotoKeyword},
            {"struct", dsl::TokenType::StructKeyword},
            {"enum", dsl::TokenType::EnumKeyword},
            {"union", dsl::TokenType::UnionKeyword},
            {"sizeof", dsl::TokenType::SizeofKeyword},
            {"typedef", dsl::TokenType::TypedefKeyword},
            {"return", dsl::TokenType::ReturnKeyword},
        };
        auto keyword_id = keywords.find(lexeme);
        if (keyword_id == keywords.end()) {
            int id = tokens_info.identifier_id.size();

            auto [it, inserted] = tokens_info.identifier_id.try_emplace(lexeme, id);
            id = it->second;

            tokens_info.tokens_info.push_back(id);
            tokens_info.tokens.push_back(dsl::TokenType::Identifier);
        }
        else {
            tokens_info.tokens.push_back(keyword_id->second);
            tokens_info.tokens_info.push_back(position);
        }
    }

    void create_token(dsl::TokensInfo &tokens_info, dsl::TokenType token_type, LexInfo &lex_info, unsigned int token_size = 1) {
        tokens_info.tokens.push_back(token_type);
        tokens_info.tokens_info.push_back(lex_info.current_text_position);
        advance(lex_info, token_size);
    }
}

bool dsl::lex(const std::string &file_text, TokensInfo &tokens_info) {
    LexInfo info = LexInfo(file_text);
    while (info.current_character != '\0') {
        if (is_whitespace(info.current_character)) {
            advance(info);
        }
        else if ((info.current_character == '_' ) || is_letter(info.current_character) ) {
            unsigned int pos = info.current_text_position;
            advance(info);
            while (info.current_character == '_' || is_letter(info.current_character) || is_digit(info.current_character)) {
                advance(info);
            }
            create_keyword_identifier(tokens_info, std::string_view(info.text.begin()+pos, info.text.begin()+info.current_text_position), pos);

        } else if (is_digit(info.current_character)) {
            unsigned int pos = info.current_text_position;
            while (is_digit(info.current_character)) {
                advance(info);
            }
            tokens_info.tokens.push_back(TokenType::IntLiteral);
            tokens_info.tokens_info.push_back(tokens_info.int_values.size());
            // TODO check int size

            // TODO check if invalid identifier
            tokens_info.int_values.push_back(std::stoi(std::string(info.text.begin()+pos, info.text.begin()+info.current_text_position)));

        }
        else {
            switch (info.current_character) {
                case '+': {
                    if (lookahead(info) == '+') {
                        create_token(tokens_info, TokenType::PlusPlus, info, 2);
                    }
                    else if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignPlus, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Plus, info, 1);
                    }
                    break;
                }
                case '-' : {
                    if (lookahead(info) == '-') {
                        create_token(tokens_info, TokenType::MinusMinus, info, 2);
                    }
                    else if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignMinus, info, 2);
                    }
                    else if (lookahead(info) == '>') {
                        create_token(tokens_info, TokenType::StructureDereference, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Minus, info, 1);
                    }
                    break;
                }
                case '*' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignMultiplication, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Star, info, 1);
                    }
                    break;
                }
                case '/' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignDivision, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Division, info, 1);
                    }
                    break;
                }
                case '%' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignModulo, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType:: Modulo, info, 1);
                    }
                    break;
                }
                case '=' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::Equals, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Assign, info, 1);
                    }
                    break;
                }
                case '!' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::NotEquals, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Not, info, 1);
                    }
                    break;
                }
                case '<': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::LessThanEquals, info, 2);
                    }
                    else if (lookahead(info) == '<') {
                        if (lookahead(info, 2) == '=') {
                            create_token(tokens_info, TokenType::AssignBitwiseLeftShift, info, 3);
                        }
                        else {
                            create_token(tokens_info, TokenType::BitwiseLeftShift, info, 2);
                        }
                    }
                    else {
                        create_token(tokens_info, TokenType::LessThan, info, 1);
                    }
                    break;
                }
                case '>': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::GreaterThanEquals, info, 2);
                    }
                    else if (lookahead(info) == '>') {
                        if (lookahead(info, 2) == '=') {
                            create_token(tokens_info, TokenType::AssignBitwiseRightShift, info, 3);
                        }
                        else {
                            create_token(tokens_info, TokenType::BitwiseRightShift, info, 2);
                        }
                    }
                    else {
                        create_token(tokens_info, TokenType::GreaterThan, info, 1);
                    }
                    break;
                }
                case '&' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignBitwiseAnd, info, 2);
                    }
                    else if (lookahead(info) == '&') {
                        create_token(tokens_info, TokenType::And, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::Ampersand, info, 1);
                    }
                    break;
                }
                case '|' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignBitwiseOr, info, 2);
                    }
                    else if (lookahead(info) == '|') {
                        create_token(tokens_info, TokenType::Or, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::BitwiseOr, info, 1);
                    }
                    break;
                }
                case '~': {
                    create_token(tokens_info, TokenType::BitwiseNot, info, 1);
                    break;
                }
                case '^': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_info, TokenType::AssignBitwiseXor, info, 2);
                    }
                    else {
                        create_token(tokens_info, TokenType::BitwiseXor, info, 1);
                    }
                    break;
                }
                case '.': {
                    create_token(tokens_info, TokenType::StructureReference, info, 1);
                    break;
                }
                case '?': {
                    create_token(tokens_info, TokenType::QuestionMark, info, 1);
                    break;
                }
                case ':': {
                    create_token(tokens_info, TokenType::Colon, info, 1);
                    break;
                }
                case ',': {
                    create_token(tokens_info, TokenType::Comma, info, 1);
                    break;
                }
                case ';': {
                    create_token(tokens_info, TokenType::Semicolon, info, 1);
                    break;
                }
                case '(': {
                    create_token(tokens_info, TokenType::ParenthesisOpen, info, 1);
                    break;
                }
                case ')': {
                    create_token(tokens_info, TokenType::ParenthesisClose, info, 1);
                    break;
                }
                case '[': {
                    create_token(tokens_info, TokenType::BracketOpen, info, 1);
                    break;
                }
                case ']': {
                    create_token(tokens_info, TokenType::BracketClose, info, 1);
                    break;
                }
                case '{': {
                    create_token(tokens_info, TokenType::BraceOpen, info, 1);
                    break;
                }
                case '}': {
                    create_token(tokens_info, TokenType::BraceClose, info, 1);
                    break;
                }
                case '\0': {
                    create_token(tokens_info, TokenType::Eof, info, 1);
                    break;
                }
                default: {
                    // TODO exception
                }
            }
        }
    }
    if (info.current_character != '\0') {
        tokens_info.tokens.push_back(TokenType::Eof);
        tokens_info.tokens_info.push_back(info.current_text_position);
    }
    return true;
}

int dsl::token_position(TokensInfo &tokens_info, int token_id, const std::string &text) {
    if ((tokens_info.tokens[token_id] >= TokenType::LiteralsBegin && tokens_info.tokens[token_id] <= TokenType::LiteralsEnd) || tokens_info.tokens[token_id] == TokenType::Identifier) {
        // with eof token there's always a token ahead
        // TODO more literals check. look ahead for valid token with position.
        int pos = tokens_info.tokens_info[token_id + 1] - 1;
        while (is_whitespace(text[pos])) pos--;
        while (is_letter(text[pos]) || is_digit(text[pos]) || text[pos] == '_') pos--;
        return pos+1;
    }
    else {
        return tokens_info.tokens_info[token_id];
    }
}