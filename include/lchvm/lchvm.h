#ifndef LCHVM_H
#define LCHVM_H

#include <stdint.h>
#include <stddef.h>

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
 * lchvm_ensure_capacity
 *
 * Parameters:
 *  - s - stack struct pointer
 *  - sz - size 
 */
void lchvm_ensure_capacity(lchvm_Stack* s, size_t sz)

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

#endif //LCHVM_H
