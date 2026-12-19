#ifndef FORTH_H
#define FORTH_H

#include <stddef.h>

/*
 * struct forth_Context
 *  The FORTH layer context.
 */
typedef struct forth_Context {
    size_t sb_size;
    size_t sb_capacity;
    char* sb_data;
} forth_Context;

/*
 * forth_reset
 *  Resets the context's string buffer.
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 */
void forth_reset(forth_Context* ctx);

/*
 * forth_put
 *  Appends the given character to the context's string buffer.
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 *  - ch - the character to put
 *
 * Notes:
 *  This function WILL ABORT if realloc fials.
 */
void forth_put(forth_Context* ctx, char ch);

/*
 * forth_delete
 *  Frees all context's dynamic memory.
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 */
void forth_delete(forth_Context* ctx);

/*
 * forth_get_word
 *  Parses a single word from the input.
 */
void forth_get_word(void);

#endif //FORTH_H
