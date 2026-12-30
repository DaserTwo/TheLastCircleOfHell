#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include <lch/lch.h>
#include <lchvm/lchvm.h>

static int trap(lchvm_Context* vm){
    // These can be static because trap cannot execute another trap.
    static uint64_t* code;
    static size_t code_sz;

    int err = forth_trap_handler(vm->trap_user, vm->allot.data[7], vm->trap_no, vm->trap_depth, vm->trap_arg, &code, &code_sz);
    if(err != FORTH_EXIT_SUCCESS) return err;

    return lchvm_execute_code(vm, code, code_sz);
}

int main(void){
    forth_Context forth = {0};
    lchvm_Context vm = {0};

    vm.trap_user = &forth;
    vm.trap = trap;

    lchvm_allot(&vm.allot, 8);

    lch_load_core(&forth);
    lch_load_tools(&forth);

    vm.allot.data[7] = 10;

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
        int base = 0;
        do {
            base = vm.allot.data[7];
            ret = forth_compile(&forth, base, &code, &code_sz);
            if(code_sz > 0 && ret == 0){
                int err = lchvm_execute_code(&vm, code, code_sz);
                if(err != LCHVM_EXIT_SUCCESS)
                    return err;
            }
        } while(ret == 0);
    }

    return 0;
}
