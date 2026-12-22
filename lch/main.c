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

    uint64_t* code = NULL;
    size_t code_sz = 0;

    while(true) {
        if(getline(&line, &line_sz, stdin) < 0){
            fprintf(stderr, "End of input: BYE!!!!\n");
            return 0;
        }

        forth_set_input(&forth, line);

        int ret = 0;
        do {
            ret = forth_compile(&forth, &code, &code_sz);
            if(code_sz > 0 && ret == 0){
                int err = lchvm_execute_code(&vm, code, code_sz);
                if(err != LCHVM_EXIT_SUCCESS)
                    return err;
            }
        } while(ret == 0);
    }

    return 0;
}
