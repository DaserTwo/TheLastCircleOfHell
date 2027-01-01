#ifndef LCHVM_H
#define LCHVM_H

#include <stdint.h>
#include <stddef.h>

#define LCHVM_EXIT_SUCCESS 0
#define LCHVM_EXIT_HLT     1

#define LCHVM_EXIT_ERROR_UNHALTED (-1)
#define LCHVM_EXIT_ERROR_CODE     (-2)
#define LCHVM_EXIT_ERROR_FETCH    (-3)

enum {
    LCHVM_OP_HLT, 
    LCHVM_OP_DNUM, 
    LCHVM_OP_ADD, 
    LCHVM_OP_HERE,
    LCHVM_OP_ALLOT,
    LCHVM_OP_FETCH,
    LCHVM_OP_STORE,
    LCHVM_OP_MOD,
    LCHVM_OP_TWO_STAR,
    LCHVM_OP_ROT,
    LCHVM_OP_DUP,
    LCHVM_OP_SWAP,
    LCHVM_OP_SLASH_MOD,
    LCHVM_OP_DROP,
    LCHVM_OP_MUL,
    LCHVM_OP_STAR_SLASH,
    LCHVM_OP_TYPE,
    LCHVM_OP_XOR,
    LCHVM_OP_EMIT,
    LCHVM_OP_OR,
    LCHVM_OP_ABORT,
    LCHVM_OP_SPACE,
    LCHVM_OP_GREATER_THAN,
    LCHVM_OP_TWO_SLASH,
    LCHVM_OP_MOVE,
    LCHVM_OP_SUB,
    LCHVM_OP_DEC,
    LCHVM_OP_EQU,
    LCHVM_OP_INC,
    LCHVM_OP_RTD,
    LCHVM_OP_MAX,
    LCHVM_OP_MIN,
    LCHVM_OP_LESS_THAN,
    LCHVM_OP_LSHIFT,
    LCHVM_OP_R_FETCH,
    LCHVM_OP_ZERO_EQUALS,
    LCHVM_OP_ZERO_LESS,
    LCHVM_OP_STAR_SLASH_MOD,
    LCHVM_OP_BYE,
    LCHVM_OP_TRAPARG,
    LCHVM_OP_RETRAP,
    LCHVM_OP_EXECUTE,
    LCHVM_OP_RET,
    LCHVM_OP_OVER,
    LCHVM_OP_DEP,
    LCHVM_OP_RSHIFT,
    LCHVM_OP_NEG,
    LCHVM_OP_DIV,
    LCHVM_OP_DTR,
    LCHVM_OP_U_LESS_THAN,
    LCHVM_OP_SPACES,
    LCHVM_OP_S_TO_D,
    LCHVM_OP_INVERT,
    LCHVM_OP_FILL,
    LCHVM_OP_COUNT,
    LCHVM_OP_ALIGN,
    LCHVM_OP_TWO_DUP,
    LCHVM_OP_TWO_STORE,
    LCHVM_OP_COMMA,
    LCHVM_OP_2SWAP,
    LCHVM_OP_2OVER,
    LCHVM_OP_CHARS,
    LCHVM_OP_2DROP,
    LCHVM_OP_CPY_BDY,
    LCHVM_OP_BODY,
    LCHVM_OP_QUIT,
    LCHVM_OP_EXIT,
    LCHVM_OP_QDUP,
    LCHVM_OP_ABS,
    LCHVM_OP_AND,
    LCHVM_OP_BL,
};

#define LCHVM_OP_PUSH_IMM ((uint64_t)1 << 63)
#define LCHVM_OP_TRAP_IMM ((uint64_t)1 << 62)
#define LCHVM_OP_EXEC_IMM ((uint64_t)1 << 61)
#define LCHVM_OP_BR_IMM   ((uint64_t)1 << 60 | (uint64_t)0 << 59 | (uint64_t)0 << 58)
#define LCHVM_OP_BT_IMM   ((uint64_t)1 << 60 | (uint64_t)1 << 59 | (uint64_t)1 << 58)
#define LCHVM_OP_BF_IMM   ((uint64_t)1 << 60 | (uint64_t)1 << 59 | (uint64_t)0 << 58)

/*
 * union lchvm_Value
 *  A value type of one element on stack (commonly refered as cell).
 */
typedef union lchvm_Value {
	int64_t i64;
	uint64_t u64;
} lchvm_Value;

/*
 * struct lchvm_Stack
 *  A FIFO structure.
 */
typedef struct lchvm_Stack {
	lchvm_Value* data;
	size_t size;
	size_t capacity;
} lchvm_Stack;

/*
 * struct lchvm_Space
 *  A dataspace as described in sepecs.
 */
typedef struct lchvm_Space {
    uint8_t* data;
    size_t size;
    size_t capacity;
} lchvm_Space;

/*
 * struct lchvm_Context
 *  The VM execution context.
 */
typedef struct lchvm_Context {
    lchvm_Stack data;
    lchvm_Stack ret;
    lchvm_Space allot;

    void* trap_user;
    uint64_t trap_arg;
    uint32_t trap_no;
    uint32_t trap_depth;
    int(*trap)(struct lchvm_Context*);

    uint64_t pc;
} lchvm_Context;

/*
 * lchvm_ensure_capacity
 *  Ensures the stack capacity (used mainly by push).
 *
 * Parameters:
 *  - s - stack struct pointer
 *  - sz - size 
 */
void lchvm_ensure_capacity(lchvm_Stack* s, size_t sz);

/*
 * lchvm_push
 *  Pushes a value on top of the stack.
 *
 * Parameters:
 *  - s - stack struct pointer
 *  - val - value to be pushed
 */
void lchvm_push(lchvm_Stack* s, lchvm_Value val);

/*
 * lchvm_pop
 *  Pops a value from the stack.
 *
 * Parameters:
 *  - s - stack struct pointer
 *
 * Returns:
 *  The poped value.
 */
lchvm_Value lchvm_pop(lchvm_Stack* s);

/*
 * lchvm_allot
 *  Works as ALLOT word.
 *
 *  Parameters:
 *   - s - data space pointer
 *   - sz - value to allot (in bytes)
 *
 *  Returns:
 *   The HERE.
 */
size_t lchvm_allot(lchvm_Space* s, int64_t sz);

/*
 * lchvm_execute_code
 *  Executes a linear code with given size on given VM context.
 *
 * Parameters:
 *  - ctx - the VM context
 *  - code - the code array
 *  - sz - size of the code
 *
 * Returns:
 *  Zero on success, any other value on error.
 */
int lchvm_execute_code(lchvm_Context* ctx, const uint64_t* code, size_t sz);

/*
 * lchvm_execute1
 *  Executes the opcode on given context.
 *
 * Parameters:
 *  - ctx - the VM context
 *  - op - the operation to execute
 *
 * Returns:
 *  Zero on success, any other negative value on error.
 *  Exception: on HLT operation it returns 1.
 */
int lchvm_execute1(lchvm_Context* ctx, uint64_t op);

#endif //LCHVM_H
