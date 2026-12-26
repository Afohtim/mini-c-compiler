#include "lexer.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include <cassert>
#include <array>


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

    void create_keyword_identifier(dsl::TokensData &tokens_info, const std::string_view &lexeme, unsigned int position) {
        constexpr std::array<std::pair<std::string_view, dsl::TokenType>, 37> keyword_list = {{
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
            }};
        static const std::unordered_map keywords(keyword_list.begin(), keyword_list.end());

        static_assert(keyword_list.size() == static_cast<int>(dsl::TokenType::KeywordsEnd) - static_cast<int>(dsl::TokenType::KeywordsBegin) + 1);
        auto keyword_id = keywords.find(lexeme);
        if (keyword_id == keywords.end()) {
            int id = tokens_info.identifier_id.size();

            auto [it, inserted] = tokens_info.identifier_id.try_emplace(lexeme, id);
            if (inserted) {
                tokens_info.identifiers.push_back(lexeme);
                assert(id + 1 == tokens_info.identifiers.size());
            }
            else {
                id = it->second;
                assert(id < tokens_info.identifiers.size());
            }

            tokens_info.tokens.push_back(dsl::TokenType::Identifier);
            tokens_info.tokens_info.push_back(id);
        }
        else {
            tokens_info.tokens.push_back(keyword_id->second);
            tokens_info.tokens_info.push_back(position);
        }
    }

    void create_token(dsl::TokensData &tokens_info, dsl::TokenType token_type, LexInfo &lex_info, unsigned int token_size = 1) {
        tokens_info.tokens.push_back(token_type);
        tokens_info.tokens_info.push_back(lex_info.current_text_position);
        advance(lex_info, token_size);
    }
}

bool dsl::lex(const std::string &file_text, TokensData &tokens_data) {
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
            create_keyword_identifier(tokens_data, std::string_view(info.text.begin()+pos, info.text.begin()+info.current_text_position), pos);

        } else if (is_digit(info.current_character)) {
            unsigned int pos = info.current_text_position;
            while (is_digit(info.current_character)) {
                advance(info);
            }
            tokens_data.tokens.push_back(TokenType::IntLiteral);
            tokens_data.tokens_info.push_back(tokens_data.int_values.size());
            // TODO check int size

            // TODO check if invalid identifier
            tokens_data.int_values.push_back(std::stoi(std::string(info.text.begin()+pos, info.text.begin()+info.current_text_position)));

        }
        else {
            switch (info.current_character) {
                case '+': {
                    if (lookahead(info) == '+') {
                        create_token(tokens_data, TokenType::PlusPlus, info, 2);
                    }
                    else if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignPlus, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Plus, info, 1);
                    }
                    break;
                }
                case '-' : {
                    if (lookahead(info) == '-') {
                        create_token(tokens_data, TokenType::MinusMinus, info, 2);
                    }
                    else if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignMinus, info, 2);
                    }
                    else if (lookahead(info) == '>') {
                        create_token(tokens_data, TokenType::StructureDereference, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Minus, info, 1);
                    }
                    break;
                }
                case '*' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignMultiplication, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Star, info, 1);
                    }
                    break;
                }
                case '/' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignDivision, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Division, info, 1);
                    }
                    break;
                }
                case '%' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignModulo, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType:: Modulo, info, 1);
                    }
                    break;
                }
                case '=' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::Equals, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Assign, info, 1);
                    }
                    break;
                }
                case '!' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::NotEquals, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Not, info, 1);
                    }
                    break;
                }
                case '<': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::LessThanEquals, info, 2);
                    }
                    else if (lookahead(info) == '<') {
                        if (lookahead(info, 2) == '=') {
                            create_token(tokens_data, TokenType::AssignBitwiseLeftShift, info, 3);
                        }
                        else {
                            create_token(tokens_data, TokenType::BitwiseLeftShift, info, 2);
                        }
                    }
                    else {
                        create_token(tokens_data, TokenType::LessThan, info, 1);
                    }
                    break;
                }
                case '>': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::GreaterThanEquals, info, 2);
                    }
                    else if (lookahead(info) == '>') {
                        if (lookahead(info, 2) == '=') {
                            create_token(tokens_data, TokenType::AssignBitwiseRightShift, info, 3);
                        }
                        else {
                            create_token(tokens_data, TokenType::BitwiseRightShift, info, 2);
                        }
                    }
                    else {
                        create_token(tokens_data, TokenType::GreaterThan, info, 1);
                    }
                    break;
                }
                case '&' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignBitwiseAnd, info, 2);
                    }
                    else if (lookahead(info) == '&') {
                        create_token(tokens_data, TokenType::And, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::Ampersand, info, 1);
                    }
                    break;
                }
                case '|' : {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignBitwiseOr, info, 2);
                    }
                    else if (lookahead(info) == '|') {
                        create_token(tokens_data, TokenType::Or, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::BitwiseOr, info, 1);
                    }
                    break;
                }
                case '~': {
                    create_token(tokens_data, TokenType::BitwiseNot, info, 1);
                    break;
                }
                case '^': {
                    if (lookahead(info) == '=') {
                        create_token(tokens_data, TokenType::AssignBitwiseXor, info, 2);
                    }
                    else {
                        create_token(tokens_data, TokenType::BitwiseXor, info, 1);
                    }
                    break;
                }
                case '.': {
                    create_token(tokens_data, TokenType::StructureReference, info, 1);
                    break;
                }
                case '?': {
                    create_token(tokens_data, TokenType::QuestionMark, info, 1);
                    break;
                }
                case ':': {
                    create_token(tokens_data, TokenType::Colon, info, 1);
                    break;
                }
                case ',': {
                    create_token(tokens_data, TokenType::Comma, info, 1);
                    break;
                }
                case ';': {
                    create_token(tokens_data, TokenType::Semicolon, info, 1);
                    break;
                }
                case '(': {
                    create_token(tokens_data, TokenType::ParenthesisOpen, info, 1);
                    break;
                }
                case ')': {
                    create_token(tokens_data, TokenType::ParenthesisClose, info, 1);
                    break;
                }
                case '[': {
                    create_token(tokens_data, TokenType::BracketOpen, info, 1);
                    break;
                }
                case ']': {
                    create_token(tokens_data, TokenType::BracketClose, info, 1);
                    break;
                }
                case '{': {
                    create_token(tokens_data, TokenType::BraceOpen, info, 1);
                    break;
                }
                case '}': {
                    create_token(tokens_data, TokenType::BraceClose, info, 1);
                    break;
                }
                case '\0': {
                    create_token(tokens_data, TokenType::Eof, info, 1);
                    break;
                }
                default: {
                    // TODO exception
                }
            }
        }
    }
    if (info.current_character == '\0') {
        tokens_data.tokens.push_back(TokenType::Eof);
        tokens_data.tokens_info.push_back(info.current_text_position);
    }
    return true;
}

int dsl::token_position(TokensData &tokens_data, int token_id, const std::string &text) {
    if ((tokens_data.tokens[token_id] >= TokenType::LiteralsBegin && tokens_data.tokens[token_id] <= TokenType::LiteralsEnd) || tokens_data.tokens[token_id] == TokenType::Identifier) {
        // with eof token there's always a token ahead
        // TODO more literals check. look ahead for valid token with position.
        int pos = tokens_data.tokens_info[token_id + 1] - 1;
        while (is_whitespace(text[pos])) pos--;
        while (is_letter(text[pos]) || is_digit(text[pos]) || text[pos] == '_') pos--;
        return pos+1;
    }
    else {
        return tokens_data.tokens_info[token_id];
    }
}