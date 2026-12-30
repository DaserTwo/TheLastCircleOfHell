#ifndef FORTH_H
#define FORTH_H

#include <stddef.h>
#include <stdint.h>

#define FORTH_EXIT_SUCCESS       0
#define FORTH_EXIT_ERROR_TRAP   (-1)
#define FORTH_EXIT_ERROR_WORD   (-2)
#define FORTH_EXIT_ERROR_RETRAP (-3)
#define FORTH_EXIT_ERROR_MODE   (-4)

#define FORTH_CONSTANT_BASE 0x00 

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
 * struct forth_Token
 *  A token returned by get_word
 */
typedef struct forth_Token {
    forth_TokenType type;
    int64_t value;
} forth_Token;

enum {
    FORTH_TRAP_DOT_QUOTE,
    FORTH_TRAP_CREATE,
    FORTH_TRAP_TICK,
    FORTH_TRAP_COLON,
    FORTH_TRAP_SEMICOLON,
    FORTH_TRAP_LB,
    FORTH_TRAP_RB,
    FORTH_TRAP_IMMEDIATE,
    FORTH_TRAP_PAREN,
    FORTH_TRAP_IF,
    FORTH_TRAP_THEN,
    FORTH_TRAP_ELSE,
    FORTH_TRAP_DOES,
};

/*
 * forth_Index
 *  A type alias for indexing.
 *  It also allowes for a special value, FORTH_INVALID_INDEX that indicates an error.
 */
typedef size_t forth_Index;
#define FORTH_INVALID_INDEX (~(forth_Index)0)

/*
 * struct forth_Record
 *  A record of a word in the registry.
 *  It holds all information about the word.
 */
typedef struct forth_Record {
    char* word;
    size_t word_length;
    uint64_t token;
    uint32_t hash;
    uint8_t type;
    uint8_t immediate;
} forth_Record;

enum {
    FORTH_RT_TOKEN = 0,
    FORTH_RT_TRAP,
    FORTH_RT_ADDRESS,
    FORTH_RT_EXECUTABLE,
};

/*
 * struct forth_Registry
 *  Collection of all registered words inside FORTH context.
 */
typedef struct forth_Registry {
    forth_Index* indices;
    forth_Record* records;
    size_t capacity;
    size_t size;
} forth_Registry;

/*
 * struct forth_Context
 *  The FORTH layer context.
 */
typedef struct forth_Context {
    forth_Registry registry;

    const char* input;

    size_t sb_size;
    size_t sb_capacity;
    char* sb_data;

    enum {
        FORTH_MODE_INTERPRETATION,
        FORTH_MODE_COMPILATION,
    } mode;
} forth_Context;

/*
 * forth_set_input
 *  Changes the input buffer.
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 *  - in - a new input
 */
void forth_set_input(forth_Context* ctx, const char* in);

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
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 *  - base - the radix base
 *
 * Returns:
 *  The parsed token.
 */
forth_Token forth_get_word(forth_Context* ctx, int base);

/*
 * forth_get_quote
 *  Parses a quote sequence.
 *
 * Parameters:
 *  - ctx - a pointer to FORTH context
 *
 * Notes:
 *  Returns via sb buffer.
 */
void forth_get_quote(forth_Context* ctx);

/*
 * forth_insert
 *  Inserts a new word into the registry.
 *
 * Parameters:
 *  - reg - the registry
 *  - word - the word name
 *  - len - the word name length (optional)
 *
 * Returns:
 *  A pointer to the newly inserted word, or NULL if the word is already present.
 */
forth_Record* forth_insert(forth_Registry* reg, const char* word, size_t len);

/*
 * forth_find_ix, forth_find
 *  Finds a record inside the registry.
 *
 * Parameters:
 *  - reg - the registry
 *  - word - the word name
 *  - len - the word name length (optional)
 *
 * Returns:
 *  forth_find returns a pointer to the record, or NULL if not found,
 *  forth_find_ix returns the record index, or FORTH_INVALID_INDEX if not found.
 */
forth_Index forth_find_ix(forth_Registry* reg, const char* word, size_t len);
forth_Record* forth_find(forth_Registry* reg, const char* word, size_t len);

/*
 * forth_compile
 *  Compiles FORTH to lchvm code.
 *
 * Parameters:
 *  - ctx - the FORTH context
 *  - base - the radix base
 *  - code - a pointer to a dynamic array where the output code will be stored.
 *  - code_sz - a poiter to the code buffer size
 * 
 * Returns:
 *  - 0 - on success
 *  - 1 - when the input is empty
 *  - (-1) - on error
 *
 * Note:
 *  This function allocates memory, it may fail and the memory should be freed.
 */
int forth_compile(forth_Context* ctx, int base, uint64_t** code, size_t* code_sz);

/*
 * forth_trap_handler
 *  Handles traps.
 *
 * Parameters:
 *  - ctx - the FORTH context
 *  - base - the radix base
 *  - trap_no - the trap number
 *  - code - a pointer to a dynamic array where the output code will be stored.
 *  - code_sz - a poiter to the code buffer size
 *
 * Returns:
 *  - 0 - on success
 */
int forth_trap_handler(forth_Context* ctx, int base, uint32_t trap_no, uint32_t depth, uint64_t arg, uint64_t** code, size_t* code_sz);

#endif //FORTH_H
