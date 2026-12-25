#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

size_t lchvm_allot(lchvm_Space* s, int64_t sz){
    assert(s);

    size_t here = s->size;

    if(sz > 0){
        here += sz;
    } else if(sz < 0){
        sz = -sz;
        if((size_t)sz > here){
            fprintf(stderr, "ERROR: Cannot ALLOT -%ld bytes from %lu.\n", sz, s->size);
            abort();
        }
        here -= sz;
    } else {
        return here;
    }

    if(here > s->capacity){
        s->capacity = (s->capacity + 8) * 2;
        s->data = realloc(s->data, s->capacity);
    }

    s->size = here;
    return here;
}
