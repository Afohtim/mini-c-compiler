#ifndef DSL_CODEGEN_H
#define DSL_CODEGEN_H

#include "lexer.h"
#include "parser.h"
#include "sema.h"


namespace dsl {
    struct CodegenData {

    };

    bool codegen(TokensData &tokens_data, ParserData &parser_data, SemaData &sema_data, CodegenData &codegen_data, std::string &output);
}


#endif //DSL_CODEGEN_H
