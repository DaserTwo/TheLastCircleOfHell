#include <lch/lch.h>

#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#define WORD(W, V) do { \
    forth_Record* r = forth_insert(&forth->registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to load the word: CORE." W "\n"); \
        abort(); \
    } \
    r->type = FORTH_RT_TOKEN; \
    r->immidiete = 0; \
    r->token = LCHVM_OP_##V; \
} while(0)

#define TRAP(W, V) do { \
    forth_Record* r = forth_insert(&forth->registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to load the word: CORE." W "\n"); \
        abort(); \
    } \
    r->type = FORTH_RT_TRAP; \
    r->immidiete = 0; \
    r->token = FORTH_TRAP_##V | LCHVM_OP_TRAP_IMM; \
} while(0)

void lch_load_tools(forth_Context* forth){
    assert(forth);

    WORD("BYE", BYE);
}
