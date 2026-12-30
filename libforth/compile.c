#include <forth/forth.h>

#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static inline void si_append(uint64_t** code, size_t* code_sz, size_t* sz, uint64_t op);

int forth_compile(forth_Context* ctx, int base, uint64_t** code, size_t* code_sz){
    assert(ctx && code && code_sz);

    size_t sz = 0;

    forth_Token tok = forth_get_word(ctx, base);

    if(tok.type == FORTH_TT_NONE)
        return 1;

    if(tok.type == FORTH_TT_NUMBER){
        if(((tok.value >> 63) & 1) != ((tok.value >> 62) & 1)){
            fprintf(stderr, "WARNING: Value %.*s is not representable in 63-bit!\n", (int)ctx->sb_size, ctx->sb_data);
        }

        switch(ctx->mode){
            case FORTH_MODE_INTERPRETATION:
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | tok.value);
                break;
            case FORTH_MODE_COMPILATION:
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | ((LCHVM_OP_PUSH_IMM | tok.value) >> 1));
                si_append(code, code_sz, &sz, LCHVM_OP_TWO_STAR);
                if(tok.value & 1) si_append(code, code_sz, &sz, LCHVM_OP_INC);
                si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
                break;
        }
        
        si_append(code, code_sz, &sz, LCHVM_OP_HLT);
        return FORTH_EXIT_SUCCESS;
    }

    assert(tok.type == FORTH_TT_WORD);

    forth_Record* r = forth_find(&ctx->registry, ctx->sb_data, ctx->sb_size);
    if(!r){
        fprintf(stderr, "ERROR: Word not found in registry: %.*s\n", (int)ctx->sb_size, ctx->sb_data);
        return FORTH_EXIT_ERROR_WORD;
    }

    switch(ctx->mode){
        case FORTH_MODE_INTERPRETATION:
            si_append(code, code_sz, &sz, r->token);
            break;
        case FORTH_MODE_COMPILATION:
        {
            if(r->immediate == 1) si_append(code, code_sz, &sz, r->token);
            else switch(r->type){
                case FORTH_RT_TOKEN:
                    si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | r->token);
                    si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
                    break;
                case FORTH_RT_TRAP:
                {
                    if(r->immediate == 2){
                        uint64_t* trap_code = NULL;
                        size_t trap_code_sz = 0;

                        int err = forth_trap_handler(ctx, base, r->token & 0xFFFFFFFF, 1, 0, &trap_code, &trap_code_sz);
                        if(err != FORTH_EXIT_SUCCESS){
                            free(trap_code);
                            return err;
                        }

                        for(size_t i = 0; i < trap_code_sz && trap_code[i] != LCHVM_OP_HLT; i++){
                            if(trap_code[i] >= (1L << 62)){
                                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | ((LCHVM_OP_PUSH_IMM | trap_code[i]) >> 1));
                                si_append(code, code_sz, &sz, LCHVM_OP_TWO_STAR);
                                if(trap_code[i] & 1) si_append(code, code_sz, &sz, LCHVM_OP_INC);
                            } else {
                                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | trap_code[i]);
                            }

                            si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
                        }

                        free(trap_code);
                        break;
                    } 
                } // fall through
                case FORTH_RT_ADDRESS:
                case FORTH_RT_EXECUTABLE:
                    si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | (r->token >> 1));
                    si_append(code, code_sz, &sz, LCHVM_OP_TWO_STAR);
                    if(r->token & 1) si_append(code, code_sz, &sz, LCHVM_OP_INC);
                    si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
                    break;
                default:
                    fprintf(stderr, "UNREACHABLE!!!\n");
                    abort();
            }
        } break;
        default:
            fprintf(stderr, "UNREACHABLE!!!\n");
            abort();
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
