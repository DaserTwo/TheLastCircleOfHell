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
    r->immediate = 0; \
    r->token = LCHVM_OP_##V; \
} while(0)

#define TRAP(W, V) do { \
    forth_Record* r = forth_insert(&forth->registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to load the word: CORE." W "\n"); \
        abort(); \
    } \
    r->type = FORTH_RT_TRAP; \
    r->immediate = 0; \
    r->token = FORTH_TRAP_##V | LCHVM_OP_TRAP_IMM; \
} while(0)

#define TRAPi(W, V) do { \
    forth_Record* r = forth_insert(&forth->registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to load the word: CORE." W "\n"); \
        abort(); \
    } \
    r->type = FORTH_RT_TRAP; \
    r->immediate = 1; \
    r->token = FORTH_TRAP_##V | LCHVM_OP_TRAP_IMM; \
} while(0)

#define TRAPc(W, V) do { \
    forth_Record* r = forth_insert(&forth->registry, W, sizeof(W) - 1); \
    if(!r) { \
        fprintf(stderr, "ERROR: Failed to load the word: CORE." W "\n"); \
        abort(); \
    } \
    r->type = FORTH_RT_TRAP; \
    r->immediate = 2; \
    r->token = FORTH_TRAP_##V | LCHVM_OP_TRAP_IMM; \
} while(0)

void lch_load_core(forth_Context* forth){
    assert(forth);

    {
        forth_Record* r = forth_insert(&forth->registry, "BASE", sizeof("BASE") - 1);
        if(!r) {
            fprintf(stderr, "ERROR: Failed to load the word: CORE.BASE\n");
            abort();
        }
        r->type = FORTH_RT_ADDRESS;
        r->immediate = 0;
        r->token = LCHVM_OP_PUSH_IMM | FORTH_CONSTANT_BASE;
    }

    WORD("+", ADD);
    WORD(".", DNUM);
    WORD("HERE", HERE);
    WORD("ALLOT", ALLOT);
    WORD("@", FETCH);
    WORD("!", STORE);
    WORD("MOD", MOD);
    WORD("2*", TWO_STAR);
    WORD("DUP", DUP);
    WORD("ROT", ROT);
    WORD("SWAP", SWAP);
    WORD("/MOD", SLASH_MOD);
    WORD("DROP", DROP);
    WORD("*", MUL);
    WORD("*/", STAR_SLASH);
    WORD("TYPE", TYPE);
    WORD("XOR", XOR);
    WORD("EMIT", EMIT);
    WORD("OR", OR);
    WORD("ABORT", ABORT);
    WORD("SPACE", SPACE);
    WORD(">", GREATER_THAN);
    WORD("2/", TWO_SLASH);
    WORD("MOVE", MOVE);
    WORD("-", SUB);
    WORD("1-", DEC);
    WORD("=", EQU);
    WORD("1+", INC);
    WORD("R>", RTD);
    WORD("MAX", MAX);
    WORD("MIN", MIN);
    WORD("<", LESS_THAN);
    WORD("LSHIFT", LSHIFT);
    WORD("R@", R_FETCH);
    WORD("0=", ZERO_EQUALS);
    WORD("0<", ZERO_LESS);
    WORD("*/MOD", STAR_SLASH_MOD);
    WORD("EXECUTE", EXECUTE);
    WORD("OVER", OVER);
    WORD("DEPTH", DEP);
    WORD("RSHIFT", RSHIFT);
    WORD("NEGATE", NEG);
    WORD("/", DIV);
    WORD(">R", DTR);
    WORD("U<", U_LESS_THAN);
    WORD("SPACES", SPACES);
    WORD("S>D", S_TO_D); 
    WORD("INVERT", INVERT);
    WORD("FILL", FILL);
    WORD("COUNT", COUNT);
    WORD("ALIGN", ALIGN);
    WORD("2DUP", TWO_DUP);
    WORD("2!", TWO_STORE);
    WORD(",", COMMA);
    WORD("2SWAP", 2SWAP);
    WORD("2OVER", 2OVER);
    WORD("CHARS", CHARS);
    WORD("2DROP", 2DROP);
    WORD(">BODY", BODY);
    WORD("QUIT", QUIT);
    WORD("EXIT", EXIT);
    WORD("?DUP", QDUP);
    WORD("ABS", ABS);
    WORD("AND", AND);
    WORD("BL", BL);

    TRAPc(".\"", DOT_QUOTE);
    TRAP("CREATE", CREATE);
    TRAP("'", TICK);
    TRAP(":", COLON);
    TRAPi(";", SEMICOLON);
    TRAPi("[", LB);
    TRAP("]", RB);
    TRAP("IMMEDIATE", IMMEDIATE);
    TRAPi("[']", TICK);
    TRAPi("(", PAREN);
    TRAPi("IF", IF);
    TRAPi("THEN", THEN);
    TRAPi("ELSE", ELSE);
    TRAP("DOES>", DOES);
}
