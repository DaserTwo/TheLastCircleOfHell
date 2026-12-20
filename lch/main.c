#include <stdio.h>
#include <stdlib.h>

#include <forth/forth.h>

int main(void){
    forth_Context forth = {0};

    char* line = NULL;
    size_t line_sz = 0;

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
            }
        } while(tok.type != FORTH_TT_NONE);
    }

    return 0;
}
