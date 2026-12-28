#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <lch/lch.h>
#include <lchvm/lchvm.h>

int main(void){
    forth_Context forth = {0};
    lchvm_Context vm = {0};

    vm.trap_user = &forth;
    vm.trap_handler = forth_trap_handler;

    lch_load_core(&forth);
    lch_load_tools(&forth);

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
