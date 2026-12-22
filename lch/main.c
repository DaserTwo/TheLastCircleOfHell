#include <stdio.h>
#include <stdlib.h>

#include <forth/forth.h>
#include <lchvm/lchvm.h>

#define FORTH_CODE(W, C) do { \
    forth_Record* r = forth_insert(&forth.registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to insert a build-in: " W "\n"); \
        abort(); \
    } \
    r->token = LCHVM_OP_##C; \
} while(0)

int main(void){
    forth_Context forth = {0};
    lchvm_Context vm = {0};

    FORTH_CODE(".", DNUM);

    char* line = NULL;
    size_t line_sz = 0;

    uint64_t code[6] = {0};
    size_t code_sz = 0;

    while(true) {
        if(getline(&line, &line_sz, stdin) < 0){
            fprintf(stderr, "End of input: BYE!!!!\n");
            return 0;
        }

        forth_set_input(&forth, line);

        forth_Token tok = {0};
        do {
            tok = forth_get_word(&forth);
            switch(tok.type){
                case FORTH_TT_NONE:
                    break;
                case FORTH_TT_NUMBER:
                    printf("NUMBER: %ld\n", tok.value);
                    break;
                case FORTH_TT_WORD:
                    printf("WORD: '%.*s'\n", (int)forth.sb_size, forth.sb_data);
                    break;
            }

            code_sz = 0;
            if(tok.type == FORTH_TT_WORD){
                forth_Index ix = forth_find_ix(&forth.registry, forth.sb_data, forth.sb_size);
                if(ix == FORTH_INVALID_INDEX){
                    fprintf(stderr, "Word not found: %.*s\n", (int)forth.sb_size, forth.sb_data);
                    forth_Record* r = forth_insert(&forth.registry, forth.sb_data, forth.sb_size);
                    if(!r){
                        fprintf(stderr, "ERROR: IMPOSSIBLE\n");
                        abort();
                    }
                    r->token = 0;
                    printf("INSERT: [0x%08X] %d:%.*s\n", r->hash, (int)r->word_length, (int)r->word_length, r->word);
                    ix = forth_find_ix(&forth.registry, forth.sb_data, forth.sb_size);
                }

                if(ix == FORTH_INVALID_INDEX){
                    fprintf(stderr, "ERROR: IMPOSSIBLE 2\n");
                    abort();
                }

                printf("INDEX: %lu\n", ix);

                forth_Record* r = forth_find(&forth.registry, forth.sb_data, forth.sb_size);
                if(r->token != 0){
                    code[code_sz++] = r->token;
                    code[code_sz++] = LCHVM_OP_HLT;
                }
            } else if(tok.type == FORTH_TT_NUMBER){
                if(tok.value >> 63 != ((tok.value >> 62) & 1)){
                    fprintf(stderr, "WARNING: Value %.*s is not representable in 63-bit!\n", (int)forth.sb_size, forth.sb_data);
                }

                code[code_sz++] = ((uint64_t)1 << 63) | tok.value;
                code[code_sz++] = LCHVM_OP_HLT;
            }

            if(code_sz > 0){
                int err = lchvm_execute_code(&vm, code, code_sz);
                if(err != LCHVM_EXIT_SUCCESS)
                    return err;
            }
        } while(tok.type != FORTH_TT_NONE);
    }

    return 0;
}
