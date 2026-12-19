#ifndef FORTH_H
#define FORTH_H

#include <stddef.h>
#include <stdint.h>

/*
 * enum forth_TokenType
 *  Type of forth_Token
 */
typedef enum {
    FORTH_TT_NONE,
    FORTH_TT_WORD,
    FORTH_TT_NUMBER
} forth_TokenType;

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
 * struct forth_Token
 *  A token returned by get_word
 */
typedef struct forth_Token {
    forth_TokenType type;
    int64_t value;
} forth_Token;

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
forth_Token forth_get_word(forth_Context* ctx, const char* in);

#endif //FORTH_H
