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
                    printf("WORD: '%*s'\n", (int)forth.sb_size, forth.sb_data);
                    break;
            }
        } while(tok.type != FORTH_TT_NONE);
    }

    return 0;
}
