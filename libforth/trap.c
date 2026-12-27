#include <forth/forth.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

int forth_trap_handler(void* user, uint32_t trap_no){
    assert(user);

    forth_Context* ctx = user;

    switch(trap_no){
        case FORTH_TRAP_EXIT:
            exit(0);
        case FORTH_TRAP_DOT_QUOTE:
        {
            forth_get_quote(ctx);
            printf("%.*s", (int)ctx->sb_size, ctx->sb_data);
        } break;
        default:
            fprintf(stderr, "ERROR: Unknown trap number: %u\n", trap_no);
            abort();
    }

    return 0;
}
