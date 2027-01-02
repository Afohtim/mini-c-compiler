#ifndef DSL_SEMA_H
#define DSL_SEMA_H

#include "parser.h"
#include <stdint.h>

namespace dsl {

    enum class TypeInfo : uint8_t {
        Signed,
        Unsigned,
    };

    enum class SemaType : uint8_t {
        Void,
        Int8,
        Int32,
        Int64,
        Pointer
    };

    struct FunctionIdInfo {
        int intern;
        int from;
        int to;
    };

    struct FunctionInfo {
        int left;
        int right;
        int intern;
        int id;
    };

    struct SemaData {
        std::vector<SemaType> types;
        std::vector<int> id;
        std::vector<FunctionInfo> function_info;
        std::vector<FunctionIdInfo> function_id_info;
    };

    bool sema(TokensData &tokens_data, ParserData &parser_data, SemaData &sema_data);
}



#endif //DSL_SEMA_H
