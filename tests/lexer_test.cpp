#include <gtest/gtest.h>
#include <string>
#include "lexer.h"

TEST(Lexer, ReturnStatement) {
    const std::string source = "return 42;";
    dsl::TokensData data;

    ASSERT_TRUE(dsl::lex(source, data));

    const std::vector<dsl::TokenType> expected = {
        dsl::TokenType::ReturnKeyword,
        dsl::TokenType::IntLiteral,
        dsl::TokenType::Semicolon,
        dsl::TokenType::Eof,
    };
    EXPECT_EQ(data.tokens, expected);
}