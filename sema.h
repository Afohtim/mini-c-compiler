#ifndef DSL_SEMA_H
#define DSL_SEMA_H

#include "parser.h"

namespace dsl {
    struct SemaData {

    };

    bool sema(TokensData &tokens_info, ParserData &parser_data, SemaData &sema_data);
}



#endif //DSL_SEMA_H
