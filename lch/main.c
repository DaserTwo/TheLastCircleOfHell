#include <stdio.h>
#include <stdlib.h>

#include <forth/forth.h>
#include <lchvm/lchvm.h>

int main(void){
    forth_Context forth = {0};
    lchvm_Context vm = {0};

    char* line = NULL;
    size_t line_sz = 0;

    uint16_t code[6] = {0};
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
                    printf("INSERT: [0x%08X] %d:%.*s\n", r->hash, (int)r->word_length, (int)r->word_length, r->word);
                    ix = forth_find_ix(&forth.registry, forth.sb_data, forth.sb_size);
                }

                if(ix == FORTH_INVALID_INDEX){
                    fprintf(stderr, "ERROR: IMPOSSIBLE 2\n");
                    abort();
                }

                printf("INDEX: %lu\n", ix);

                if(ix == 0){
                    code[code_sz++] = LCHVM_OP_DNUM;
                    code[code_sz++] = LCHVM_OP_HLT;
                }
            } else if(tok.type == FORTH_TT_NUMBER){
                if(tok.value >> 56){
                    code[code_sz++] = 0x8000 | (tok.value >> 56);
                    code[code_sz++] = 0xC000 | ((tok.value >> 42) & 0x3FFF);
                    code[code_sz++] = 0xC000 | ((tok.value >> 28) & 0x3FFF);
                    code[code_sz++] = 0xC000 | ((tok.value >> 14) & 0x3FFF);
                    code[code_sz++] = 0xC000 | (tok.value & 0x3FFF);
                } else if(tok.value >> 42){
                    code[code_sz++] = 0x8000 | (tok.value >> 42);
                    code[code_sz++] = 0xC000 | ((tok.value >> 28) & 0x3FFF);
                    code[code_sz++] = 0xC000 | ((tok.value >> 14) & 0x3FFF);
                    code[code_sz++] = 0xC000 | (tok.value & 0x3FFF);
                } else if(tok.value >> 28){
                    code[code_sz++] = 0x8000 | (tok.value >> 28);
                    code[code_sz++] = 0xC000 | ((tok.value >> 14) & 0x3FFF);
                    code[code_sz++] = 0xC000 | (tok.value & 0x3FFF);
                } else if(tok.value >> 14){
                    code[code_sz++] = 0x8000 | (tok.value >> 14);
                    code[code_sz++] = 0xC000 | (tok.value & 0x3FFF);
                } else {
                    code[code_sz++] = 0x8000 | tok.value;
                }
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
