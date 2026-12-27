#include <forth/forth.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

// https://en.wikipedia.org/wiki/Jenkins_hash_function
static uint32_t s_hash(const char* word, size_t len);

forth_Record* forth_insert(forth_Registry* reg, const char* word, size_t len){
    assert(reg && word);

    if(len == 0)
        len = strlen(word);

    uint32_t hash = s_hash(word, len);

    forth_Index p = 0;
    forth_Index q = reg->size == 0 ? 0 : (reg->size - 1);
    while(q > p){
        forth_Index m = (p + q) / 2;
        forth_Record* mr = &reg->records[reg->indices[m]];
        
        if(mr->hash == hash && mr->word_length == len && strncmp(word, mr->word, len) == 0)
            return NULL;
        else if(hash >= mr->hash)
            p = m + 1;
        else 
            q = m == 0 ? 0 : (m - 1);
    }

    if(p == q && p < reg->size){
        forth_Index ix = reg->indices[p];
        if(reg->records[ix].hash == hash && reg->records[ix].word_length == len && strncmp(word, reg->records[ix].word, len) == 0)
            return NULL;
    }

    // Now q is NEAR our destination and we know the word is not present
    while(q < reg->size && reg->records[reg->indices[q]].hash <= hash)
        q++;
    
    if(reg->size + 1 >= reg->capacity){
        reg->capacity = (reg->capacity + 1) * 2;
        reg->indices = realloc(reg->indices, reg->capacity * sizeof(*reg->indices));
        reg->records = realloc(reg->records, reg->capacity * sizeof(*reg->records));

        if(!reg->indices || !reg->records){
            fprintf(stderr, "ERROR: Failed to reallocate registry while inserting a word: %*s\n", (int)len, word);
            fprintf(stderr, "NOTE: Buy More RAM(TM)!\n");
            abort();
        }
    }

    char* w = malloc(len);
    if(!w){
        fprintf(stderr, "ERROR: Failed to allocate a word buffer while inserting a word: %*s\n", (int)len, word);
        fprintf(stderr, "NOTE: Buy More RAM(TM)!\n");
        abort();
    }

    memcpy(w, word, len);

    reg->records[reg->size] = (forth_Record){
        .word = w,
        .word_length = len,
        .hash = hash,
    };

    memmove(&reg->indices[q + 1], &reg->indices[q], (reg->size - q) * sizeof(*reg->indices));
    reg->indices[q] = reg->size;

    reg->size++;

    return &reg->records[reg->size - 1];
}

forth_Index forth_find_ix(forth_Registry* reg, const char* word, size_t len){
    assert(reg && word);

    if(len == 0)
        len = strlen(word);

    uint32_t hash = s_hash(word, len);

    forth_Index p = 0;
    forth_Index q = reg->size == 0 ? 0 : (reg->size - 1);
    while(q > p){
        forth_Index m = (p + q) / 2;
        forth_Record* mr = &reg->records[reg->indices[m]];
        
        if(mr->hash == hash && mr->word_length == len && strncmp(word, mr->word, len) == 0)
            return reg->indices[m];
        else if(hash >= mr->hash)
            p = m + 1;
        else 
            q = m == 0 ? 0 : (m - 1);
    }

    if(p == q && p < reg->size){
        forth_Index ix = reg->indices[p];
        if(reg->records[ix].hash == hash && reg->records[ix].word_length == len && strncmp(word, reg->records[ix].word, len) == 0)
            return ix;
    }

    return FORTH_INVALID_INDEX;
}

forth_Record* forth_find(forth_Registry* reg, const char* word, size_t len){
    forth_Index ix = forth_find_ix(reg, word, len);
    if(ix != FORTH_INVALID_INDEX)
        return &reg->records[ix];
    return NULL;
}

static uint32_t s_hash(const char* word, size_t len){
    uint32_t hash = 0;
    for(size_t i = 0; i < len; i++){
        hash += word[i];
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;
    return hash;
}
