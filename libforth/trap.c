#include <forth/forth.h>

#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

static inline void si_append(uint64_t** code, size_t* code_sz, size_t* sz, uint64_t op);

int forth_trap_handler(forth_Context* ctx, int base, uint32_t trap_no, uint32_t depth, uint64_t arg, uint64_t** code, size_t* code_sz){
    assert(ctx && code && code_sz);

    size_t sz = 0;

    switch(trap_no){
        case FORTH_TRAP_DOT_QUOTE:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: dot quote: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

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
                    forth_Token tok = forth_get_word(ctx, base);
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
        case FORTH_TRAP_TICK:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: tick: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            forth_Token tok = forth_get_word(ctx, base);

            if(tok.type == FORTH_TT_NUMBER){
                // NOTE: This is not a strictly standard behavior,
                //       but many FORTH implementations do just that
                //       and we can too.
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | tok.value);
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | (uint64_t)1 << 62);
                si_append(code, code_sz, &sz, LCHVM_OP_TWO_STAR);
                si_append(code, code_sz, &sz, LCHVM_OP_OR);
                si_append(code, code_sz, &sz, LCHVM_OP_HLT);
                return FORTH_EXIT_SUCCESS;
            }

            if(tok.type != FORTH_TT_WORD){
                fprintf(stderr, "ERROR: Expected a name!\n");
                abort();
            }

            forth_Record* r = forth_find(&ctx->registry, ctx->sb_data, ctx->sb_size);
            if(!r){
                fprintf(stderr, "ERROR: Word is not defined: %.*s\n", (int)ctx->sb_size, ctx->sb_data);
                abort();
            }

            if(r->type == FORTH_RT_TOKEN){
                assert(r->token < (uint64_t)1 << 62);
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | r->token);
            } else {
                si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | (r->token >> 1));
                si_append(code, code_sz, &sz, LCHVM_OP_TWO_STAR);
                if((r->token & 1)){
                    si_append(code, code_sz, &sz, LCHVM_OP_INC);
                }
            }
        } break;
        case FORTH_TRAP_COLON:
        {
            if(ctx->mode != FORTH_MODE_INTERPRETATION){
                fprintf(stderr, "ERROR: FORTH context not in interpretation mode!\n");
                return FORTH_EXIT_ERROR_MODE;
            }

            switch(depth){
                case 1:
                    si_append(code, code_sz, &sz, LCHVM_OP_HERE);
                    si_append(code, code_sz, &sz, LCHVM_OP_TRAPARG);
                    si_append(code, code_sz, &sz, LCHVM_OP_RETRAP);
                    break;
                case 2:
                {
                    forth_Token tok = forth_get_word(ctx, base);
                    if(tok.type != FORTH_TT_WORD){
                        fprintf(stderr, "ERROR: Expected a name!\n");
                        abort();
                    }

                    forth_Record* r = forth_insert(&ctx->registry, ctx->sb_data, ctx->sb_size);
                    if(!r){
                        fprintf(stderr, "ERROR: Word redefinition: %.*s\n", (int)ctx->sb_size, ctx->sb_data);
                        abort();
                    }

                    r->type = FORTH_RT_EXECUTABLE;
                    r->token = LCHVM_OP_EXEC_IMM | arg;

                    ctx->mode = FORTH_MODE_COMPILATION;
                } break;
                default:
                    fprintf(stderr, "ERROR: colon: Too deep retrap!\n");
                    return FORTH_EXIT_ERROR_RETRAP;
            }
        } break;
        case FORTH_TRAP_SEMICOLON:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: semicolon: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            if(ctx->mode != FORTH_MODE_COMPILATION){
                fprintf(stderr, "ERROR: FORTH context not in compilation mode!\n");
                return FORTH_EXIT_ERROR_MODE;
            }
            
            si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | LCHVM_OP_RET);
            si_append(code, code_sz, &sz, LCHVM_OP_COMMA);

            ctx->mode = FORTH_MODE_INTERPRETATION;
        } break;
        case FORTH_TRAP_LB:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: left bracket: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            if(ctx->mode != FORTH_MODE_COMPILATION){
                fprintf(stderr, "ERROR: FORTH context not in compilation mode!\n");
                return FORTH_EXIT_ERROR_MODE;
            }

            ctx->mode = FORTH_MODE_INTERPRETATION;
        } break;
        case FORTH_TRAP_RB:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: right bracket: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            if(ctx->mode != FORTH_MODE_INTERPRETATION){
                fprintf(stderr, "ERROR: FORTH context not in interpretation mode!\n");
                return FORTH_EXIT_ERROR_MODE;
            }

            ctx->mode = FORTH_MODE_COMPILATION;
        } break;
        case FORTH_TRAP_IMMEDIATE:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: IMMEDIATE: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            assert(ctx->registry.size > 0);

            forth_Record* r = &ctx->registry.records[ctx->registry.size - 1];
            if(r->type == FORTH_RT_TOKEN || r->type == FORTH_RT_TRAP){
                fprintf(stderr, "ERROR: Cannot make a build-in immediate!\n");
                return FORTH_EXIT_ERROR_TRAP;
            }

            r->immediate = 1;
        } break;
        case FORTH_TRAP_PAREN:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: paren: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }
            
            const char* in = ctx->input;
            while(*in && *in != ')')
                in++;

            if(*in != ')'){
                fprintf(stderr, "ERROR: Paren must end in the same line.\n");
                abort();
            }

            in++;
            ctx->input = in;
        } break;
        case FORTH_TRAP_IF:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: IF: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            si_append(code, code_sz, &sz, LCHVM_OP_HERE);
            si_append(code, code_sz, &sz, LCHVM_OP_DTR);
            si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | LCHVM_OP_BF_IMM);
            si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
        } break;
        case FORTH_TRAP_THEN:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: THEN: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            si_append(code, code_sz, &sz, LCHVM_OP_HERE);
            si_append(code, code_sz, &sz, LCHVM_OP_R_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_SUB);
            si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | 8);
            si_append(code, code_sz, &sz, LCHVM_OP_SUB);
            si_append(code, code_sz, &sz, LCHVM_OP_R_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_OR);
            si_append(code, code_sz, &sz, LCHVM_OP_RTD);
            si_append(code, code_sz, &sz, LCHVM_OP_STORE);
        } break;
        case FORTH_TRAP_ELSE:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: THEN: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            si_append(code, code_sz, &sz, LCHVM_OP_HERE);
            si_append(code, code_sz, &sz, LCHVM_OP_R_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_SUB);
            si_append(code, code_sz, &sz, LCHVM_OP_R_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_FETCH);
            si_append(code, code_sz, &sz, LCHVM_OP_OR);
            si_append(code, code_sz, &sz, LCHVM_OP_RTD);
            si_append(code, code_sz, &sz, LCHVM_OP_STORE);
            si_append(code, code_sz, &sz, LCHVM_OP_HERE);
            si_append(code, code_sz, &sz, LCHVM_OP_DTR);
            si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | LCHVM_OP_BR_IMM);
            si_append(code, code_sz, &sz, LCHVM_OP_COMMA);
        } break;
        case FORTH_TRAP_DOES:
        {
            if(depth != 1){
                fprintf(stderr, "ERROR: THEN: Too deep retrap!\n");
                return FORTH_EXIT_ERROR_RETRAP;
            }

            assert(ctx->registry.size > 0);
            
            forth_Record* r = &ctx->registry.records[ctx->registry.size - 1];
            if(r->type == FORTH_RT_TOKEN || r->type == FORTH_RT_TRAP){
                fprintf(stderr, "ERROR: Cannot change build-in's body!\n");
                return FORTH_EXIT_ERROR_TRAP;
            }

            assert(r->type == FORTH_RT_ADDRESS || r->type == FORTH_RT_EXECUTABLE);

            uint32_t addr = r->token & 0xFFFFFFFF;
            if(r->type == FORTH_RT_ADDRESS){
                r->type = FORTH_RT_EXECUTABLE;
                r->token = LCHVM_OP_EXEC_IMM | addr;
            }

            si_append(code, code_sz, &sz, LCHVM_OP_PUSH_IMM | addr);
            si_append(code, code_sz, &sz, LCHVM_OP_CPY_BDY);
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
