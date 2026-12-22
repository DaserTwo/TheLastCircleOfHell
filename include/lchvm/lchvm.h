#ifndef LCHVM_H
#define LCHVM_H

#include <stdint.h>
#include <stddef.h>

#define LCHVM_EXIT_SUCCESS 0
#define LCHVM_EXIT_HLT 1

#define LCHVM_EXIT_ERROR_UNHALTED (-1)
#define LCHVM_EXIT_ERROR_CODE     (-2)

#define LCHVM_OP_HLT  0x0000
#define LCHVM_OP_DNUM 0x0001
#define LCHVM_OP_ADD  0x0002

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
 * struct lchvm_Context
 *  The VM execution context.
 */
typedef struct lchvm_Context {
    lchvm_Stack data;
    lchvm_Stack ret;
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
