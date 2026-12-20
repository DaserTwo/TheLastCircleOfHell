#include <lchvm/lchvm.h>

#include <stdio.h>
#include <assert.h>

int lchvm_execute_code(lchvm_Context* ctx, const uint16_t* code, size_t sz){
    assert(ctx && code);

    size_t ix = 0;
    while(ix < sz){
        int err = lchvm_execute1(ctx, code[ix]);
        if(err == LCHVM_EXIT_HLT)
            return LCHVM_EXIT_SUCCESS;
        else if(err != LCHVM_EXIT_SUCCESS)
            return err;
        ix++;
    }

    return LCHVM_EXIT_ERROR_UNHALTED;
}

int lchvm_execute1(lchvm_Context* ctx, uint16_t op){
    assert(ctx);

    if(op & 0x8000){
        // We have a PUSH-like!
        lchvm_Value top = {0};
        if(op & 0x4000){
            // It's EXT!!!
            top = lchvm_pop(&ctx->data);
        } else if(op & 0x2000) {
            // We push negative value!
            top.i64 = -1;
        }

        top.u64 = (top.u64 << 14) | (op & 0x3FFF);
        lchvm_push(&ctx->data, top);
        return LCHVM_EXIT_SUCCESS;
    }

    switch(op){
        case LCHVM_OP_HLT:
            return LCHVM_EXIT_HLT;
        case LCHVM_OP_DNUM:
        {
            lchvm_Value top = lchvm_pop(&ctx->data);
            printf("%ld", top.i64);
        } break;
        default:
            return LCHVM_EXIT_ERROR_CODE;
    }

    return LCHVM_EXIT_SUCCESS;
}
