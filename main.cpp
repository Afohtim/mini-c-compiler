#include <iostream>
#include "codegen.h"

int main() {
    std::string program = "int main() {\n"
                          "return 42;\n"
                          "}\n";
    dsl::TokensData tokens_data;
    dsl::ParserData parser_data;
    dsl::SemaData sema_data;
    dsl::CodegenData codegen_data;
    dsl::lex(program, tokens_data);
    dsl::parse(tokens_data, parser_data);
    // dsl::sema(tokens_data, parser_data, sema_data);
    std::string output_data;
    dsl::codegen(tokens_data, parser_data, sema_data, codegen_data, output_data);
    return 0;
}