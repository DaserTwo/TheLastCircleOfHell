#include <forth/forth.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

void forth_set_input(forth_Context* ctx, const char* in){
    assert(ctx && in);

    ctx->input = in;
}

void forth_reset(forth_Context* ctx){
    assert(ctx);

    ctx->sb_size = 0;
}

void forth_put(forth_Context* ctx, char ch){
    assert(ctx);

    if(ctx->sb_size + 1 >= ctx->sb_capacity){
        ctx->sb_capacity = (ctx->sb_capacity + 1) * 2;
        ctx->sb_data = realloc(ctx->sb_data, ctx->sb_capacity);

        if(!ctx->sb_data){
            fprintf(stderr, "ERROR: Failed to reallocate sb buffer!\n");
            fprintf(stderr, "NOTE: Buy More RAM(TM)!\n");
            abort();
        }
    }

    ctx->sb_data[ctx->sb_size++] = ch;
    ctx->sb_data[ctx->sb_size] = 0;
}

void forth_delete(forth_Context* ctx){
    assert(ctx);

    for(size_t i = 0; i < ctx->registry.size; i++){
        free(ctx->registry.records[i].word);
    }

    ctx->registry.size = 0;
    ctx->registry.capacity = 0;
    free(ctx->registry.indices);
    free(ctx->registry.records);

    ctx->sb_size = 0;
    ctx->sb_capacity = 0;
    free(ctx->sb_data);
}
