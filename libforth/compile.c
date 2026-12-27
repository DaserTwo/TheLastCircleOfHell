#include <forth/forth.h>

#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static inline void si_append(uint64_t** code, size_t* code_sz, size_t* sz, uint64_t op);

int forth_compile(forth_Context* ctx, uint64_t** code, size_t* code_sz){
    assert(ctx && code && code_sz);

    size_t sz = 0;

    forth_Token tok = forth_get_word(ctx);

    if(tok.type == FORTH_TT_NONE)
        return 1;

    if(tok.type == FORTH_TT_NUMBER){
        if(tok.value >> 63 != ((tok.value >> 62) & 1)){
            fprintf(stderr, "WARNING: Value %.*s is not representable in 63-bit!\n", (int)ctx->sb_size, ctx->sb_data);
        }

        si_append(code, code_sz, &sz, ((uint64_t)1 << 63) | tok.value);
        si_append(code, code_sz, &sz, LCHVM_OP_HLT);
        return 0;
    }

    assert(tok.type == FORTH_TT_WORD);

    // TEMPROARY
    // if(ctx->sb_size == 2 && strncmp(ctx->sb_data, ".\"", 2) == 0){
    //     const char* in = ctx->input;
    //     if(!*in){
    //         fprintf(stderr, "ERROR: Expected end of quote.\n");
    //         abort();
    //     }
    //     in++;
    //
    //     while(*in && *in != '\"'){
    //         si_append(code, code_sz, &sz, ((uint64_t)1 << 63) | *in);
    //         si_append(code, code_sz, &sz, LCHVM_OP_EMIT);
    //         in++;
    //     }
    //
    //     if(*in != '\"'){
    //         fprintf(stderr, "ERROR: Expected end of quote.\n");
    //         abort();
    //     }
    //
    //     in++;
    //
    //     si_append(code, code_sz, &sz, LCHVM_OP_HLT);
    //     ctx->input = in;
    //
    //     return 0;
    // }

    // TODO: EXECUTE case
    // TODO: mode

    forth_Record* r = forth_find(&ctx->registry, ctx->sb_data, ctx->sb_size);
    if(!r){
        fprintf(stderr, "ERROR: Word not found in register: %.*s\n", (int)ctx->sb_size, ctx->sb_data);
        return -1;
    }

    switch(r->type){
        case FORTH_RT_TOKEN:
        case FORTH_RT_TRAP:
            si_append(code, code_sz, &sz, r->token);
            break;
        default:
            fprintf(stderr, "UNREACHABLE!!!\n");
            abort();
    }

    si_append(code, code_sz, &sz, LCHVM_OP_HLT);

    return 0;
}

static inline void si_append(uint64_t** code, size_t* code_sz, size_t* sz, uint64_t op){
    if(*sz + 1 >= *code_sz){
        *code_sz = (*code_sz + 1) * 2;
        *code = realloc(*code, *code_sz * sizeof(op));

        if(!*code){
            fprintf(stderr, "ERROR: Failed to reallocate the code buffer!\n");
            fprintf(stderr, "NOTE: Buy More RAM(TM)!\n");
            abort();
        }
    }

    (*code)[*sz] = op;
    (*sz)++;
}
