#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

void lchvm_ensure_capacity(lchvm_Stack* s, size_t sz){
	assert(s);

	if(sz > s->capacity - s->size){
		size_t new_cap = s->capacity;
		new_cap = (new_cap + 1) * 2;
		if(sz > new_cap - s->size){
			new_cap = s->size + sz;
		}

		void *temp = realloc(s->data, new_cap * sizeof(*s->data));
	
		if(!temp){
			fprintf(stderr, "memory reallocation failed\n");
			abort();
		}
		
		s->capacity = new_cap;
		s->data = temp;
	}

}

void lchvm_push(lchvm_Stack* s, lchvm_Value val){

	lchvm_ensure_capacity(s, 1);

	s->data[s->size++] = val;
}

lchvm_Value lchvm_pop(lchvm_Stack* s){

	assert(s);

	if(s->size == 0){
		fprintf(stderr, "nothing to be returned (stack is empty)\n");
		abort();
	}
	
	return s->data[--s->size];
}
