#include <fstream>
#include <sstream>

#include "codegen.h"

int main(int argc, char** argv) {
    if (argc != 3) return 0;
    std::ifstream input(argv[1], std::ios::binary);
    std::ofstream output(argv[2]);



    std::ostringstream contents;
    contents << input.rdbuf();
    const std::string program = contents.str();

    dsl::TokensData tokens_data;
    dsl::ParserData parser_data;
    dsl::SemaData sema_data;
    dsl::CodegenData codegen_data;
    dsl::lex(program, tokens_data);
    dsl::parse(tokens_data, parser_data);
    // dsl::sema(tokens_data, parser_data, sema_data);
    std::string output_data;
    if (!dsl::codegen(tokens_data, parser_data, sema_data, codegen_data, output_data)) {
        return 1;
    }
    output << output_data;
    return 0;
}