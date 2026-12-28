#include <forth/forth.h>

#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static inline void si_append(uint64_t** code, size_t* code_sz, size_t* sz, uint64_t op);

int forth_trap_handler(forth_Context* ctx, uint32_t trap_no, uint32_t depth, uint64_t arg, uint64_t** code, size_t* code_sz){
    assert(ctx && code && code_sz);

    size_t sz = 0;

    switch(trap_no){
        case FORTH_TRAP_DOT_QUOTE:
        {
            forth_get_quote(ctx);

            for(size_t i = 0; i < ctx->sb_size; i++){
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | ctx->sb_data[i]);
                si_append(code, code_sz, &sz, LCHVM_OP_EMIT);
            }
        } break;
        case FORTH_TRAP_CREATE:
        {
            switch(depth){
                case 1:
                    si_append(code, code_sz, &sz, LCHVM_OP_HERE);
                    si_append(code, code_sz, &sz, LCHVM_OP_TRAPARG);
                    si_append(code, code_sz, &sz, LCHVM_OP_RETRAP);
                    break;
                case 2:
                {
                    forth_Token tok = forth_get_word(ctx);
                    if(tok.type != FORTH_TT_WORD){
                        fprintf(stderr, "ERROR: Expected a name!\n");
                        abort();
                    }

                    forth_Record* r = forth_insert(&ctx->registry, ctx->sb_data, ctx->sb_size);
                    if(!r){
                        fprintf(stderr, "ERROR: Word redefinition: %.*s\n", (int)ctx->sb_size, ctx->sb_data);
                        abort();
                    }

                    r->type = FORTH_RT_ADDRESS;
                    r->token = LCHVM_OP_PUSH_IMM | arg;
                } break;
                default:
                    fprintf(stderr, "ERROR: CREATE: Too deep retrap!\n");
                    return FORTH_EXIT_ERROR_RETRAP;
            }
        } break;
        default:
            fprintf(stderr, "ERROR: Unknown trap number: %u\n", trap_no);
            return FORTH_EXIT_ERROR_TRAP;
    }

    si_append(code, code_sz, &sz, LCHVM_OP_HLT);

    return FORTH_EXIT_SUCCESS;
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
