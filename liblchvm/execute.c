#include <lchvm/lchvm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static inline int si_fetch(lchvm_Context* ctx, uint64_t* op);

int lchvm_execute_code(lchvm_Context* ctx, const uint64_t* code, size_t sz){
    assert(ctx && code);

    size_t ix = 0;
    while(ix < sz){
        int err = lchvm_execute1(ctx, code[ix]);
        switch(err){
            case LCHVM_EXIT_SUCCESS:
                break;
            case LCHVM_EXIT_HLT:
                return LCHVM_EXIT_SUCCESS;
            default:
                return err;
        }

        uint64_t op = 0;
        while(ctx->pc != 0 && ctx->trap_depth == 0){
            fprintf(stderr, "[PC]: 0x%016lX\n", ctx->pc);
            err = si_fetch(ctx, &op);
            if(err != LCHVM_EXIT_SUCCESS)
                return err;

            err = lchvm_execute1(ctx, op);
            switch(err){
                case LCHVM_EXIT_SUCCESS:
                    break;
                case LCHVM_EXIT_HLT:
                    return LCHVM_EXIT_SUCCESS;
                default:
                    return err;
            }
        }
        
        ix++;
    }

    return LCHVM_EXIT_ERROR_UNHALTED;
}

int lchvm_execute1(lchvm_Context* ctx, uint64_t op){
    assert(ctx);

    if(op >> 63){
        // We have a PUSH
        lchvm_Value top = {0};
        top.u64 = op << 1;
        top.i64 = top.i64 >> 1;
        lchvm_push(&ctx->data, top);
        return LCHVM_EXIT_SUCCESS;
    }

    if(op >> 62){
        // We have a TRAP
        assert(ctx->trap);
        
        if(ctx->trap_depth != 0){
            fprintf(stderr, "ERROR: A trap trapped itself!!!\n");
            abort();
        }

        ctx->trap_arg = 0;
        ctx->trap_depth = 1;
        ctx->trap_no = op & 0xFFFFFFFF;

        int err = ctx->trap(ctx);
        ctx->trap_no = 0;
        ctx->trap_depth = 0;

        return err;
    }

    if(op >> 61){
        // We have a EXEC
        uint64_t addr = (op << 3) >> 3;
        lchvm_push(&ctx->ret, (lchvm_Value){ .u64 = ctx->pc });
        ctx->pc = addr;
        return LCHVM_EXIT_SUCCESS;
    }

    if(op >> 60){
        // We have a BR
        int32_t of = op & 0xFFFFFFFF;
        if(!((op >> 59) & 1)){
            ctx->pc += of;
        } else {
            lchvm_Value cnd = lchvm_pop(&ctx->data);
            if((((op >> 58) & 1) && cnd.u64 != 0) || (!((op >> 58) & 1) && cnd.u64 == 0))
                ctx->pc += of;
        }

        return LCHVM_EXIT_SUCCESS;
    }

    switch(op){
        case LCHVM_OP_HLT:
            return LCHVM_EXIT_HLT;
        case LCHVM_OP_DNUM:
        {
            // TODO: ALRIGHT! There is a strange edge case for (1<<63) that prints garbage. IDK, we support 63bit numbers anyway.
            int base = ctx->allot.data[7];
            if(base < 2 || base > 36){
                fprintf(stderr, "WARNING: Bad base: %d\n", base);
                base = 10;
            }

            int64_t v = lchvm_pop(&ctx->data).i64;
            char tmp[66] = {0};
            char sign = 0;
            if(v < 0){
                sign = '-';
                v = -v;
            }

            int i = 64;
            do {
                int n = v % base;
                v /= base;
                if(n < 10) tmp[i] = '0' + n;
                else       tmp[i] = 'A' + n - 10;
                i--;
            } while(v > 0 && i >= 0);

            if(sign) tmp[i] = sign;
            else     i++;

            printf("%s", &tmp[i]);
        } break;
        case LCHVM_OP_ADD:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value v = { .u64 = a.u64 + b.u64 };
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_HERE:
        {
            lchvm_push(&ctx->data, (lchvm_Value){ .u64 = ctx->allot.size });
        } break;
        case LCHVM_OP_ALLOT:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_allot(&ctx->allot, a.i64);
        } break;
        case LCHVM_OP_FETCH:
        {
            lchvm_Value addr = lchvm_pop(&ctx->data);
            if(addr.u64 + 8 > ctx->allot.size){
                fprintf(stderr, "Failed to fetch from an address for ALLOT: 0x%016lX\n", addr.u64);
                abort();
            }
            
            lchvm_Value v = { .u64 = 0 };
            for(int i = 0; i < 8; i++){
                v.u64 = (v.u64 << 8) | ctx->allot.data[addr.u64 + i];
            }

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_STORE:
        {
            lchvm_Value addr = lchvm_pop(&ctx->data);
            if(addr.u64 + 8 > ctx->allot.size){
                fprintf(stderr, "Failed to store to an address for ALLOT: 0x%016lX\n", addr.u64);
                abort();
            }
            
            lchvm_Value v = lchvm_pop(&ctx->data);
            for(int i = 0; i < 8; i++){
                ctx->allot.data[addr.u64 + i] = (v.u64 >> (8*(7 - i))) & 0xFF;
            }
        } break;
        case LCHVM_OP_MOD:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            if(a.i64 == 0){
                fprintf(stderr, "MOD: division by zero\n");
                abort();
            }

            lchvm_Value v = {0};
            v.i64 = b.i64 % a.i64;
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_TWO_STAR:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value v = {0};

            v.u64 = a.u64 << 1;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_DUP:
        {     
            lchvm_Value a = lchvm_pop(&ctx->data);

            lchvm_push(&ctx->data, a);
            lchvm_push(&ctx->data, a);
        } break;
        case LCHVM_OP_ROT:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value c = lchvm_pop(&ctx->data);

            lchvm_push(&ctx->data, a);
            lchvm_push(&ctx->data, c);
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_SWAP:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_push(&ctx->data, a);
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_SLASH_MOD:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            if(a.i64 == 0){
                fprintf(stderr, "/MOD: division by zero\n");
                abort();
            }   

            lchvm_Value rem = {0};
            lchvm_Value quot = {0};

            rem.i64 = b.i64 % a.i64;
            quot.i64 = b.i64 / a.i64;

            lchvm_push(&ctx->data, rem);
            lchvm_push(&ctx->data, quot);
        } break;
        case LCHVM_OP_DROP:
        {
            lchvm_pop(&ctx->data);
        } break;
        case LCHVM_OP_MUL:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = { .u64 = a.u64 * b.u64 };

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_STAR_SLASH:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value c = lchvm_pop(&ctx->data);

            if(a.i64 == 0){
                fprintf(stderr, "*/: division by zero\n");
                abort();
            }

            __int128 result = (__int128)c.i64 * b.i64;
            result /= a.i64;

            lchvm_Value v = {0};
            v.i64 = (int64_t)result;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_TYPE:
        {
            lchvm_Value len = lchvm_pop(&ctx->data);
            lchvm_Value addr = lchvm_pop(&ctx->data);

            if(len.u64 == 0)
                break;

            if(addr.u64 > ctx->allot.size || len.u64 > ctx->allot.size - addr.u64){
                fprintf(stderr, "TYPE: invalid memory address\n");
                abort();
            }

            fwrite(&ctx->allot.data[addr.u64], 1, len.u64, stdout);
        } break;
        case LCHVM_OP_XOR:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = { .u64 = a.u64 ^ b.u64 };

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_EMIT:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);

            putchar(a.u64 & 0xFF);
        } break;
        case LCHVM_OP_OR:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = { .u64 = a.u64 | b.u64 };

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_ABORT:
        {
            ctx->data.size = 0;
            ctx->ret.size = 0;
            abort();
        } break;
        case LCHVM_OP_SPACE:
        {
            putchar(' ');
        } break;
        case LCHVM_OP_GREATER_THAN:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = {0};

            v.u64 = b.i64 > a.i64 ? UINT64_MAX : 0;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_TWO_SLASH:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value v = {0};

            v.u64 = (a.u64 >> 1) | (a.u64 & (1ULL << 63));

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_MOVE:
        {
            lchvm_Value len = lchvm_pop(&ctx->data);
            lchvm_Value dest = lchvm_pop(&ctx->data);
            lchvm_Value src = lchvm_pop(&ctx->data);

            if(src.u64 > ctx->allot.size || len.u64 > ctx->allot.size - src.u64){
                fprintf(stderr, "MOVE: invalid source address\n");
                abort();
            }

            if(dest.u64 > ctx->allot.size || len.u64 > ctx->allot.size - dest.u64){
                fprintf(stderr, "MOVE: invalid destination address\n");
                abort();
            }

            memmove(
                &ctx->allot.data[dest.u64],
                &ctx->allot.data[src.u64],
                len.u64
            );
        } break;	
        case LCHVM_OP_SUB:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value v = { .u64 = b.u64 - a.u64 };
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_RTD:
        {
            lchvm_Value x = lchvm_pop(&ctx->ret);
            lchvm_push(&ctx->data, x);
        } break;
        case LCHVM_OP_DEC:
        {
            lchvm_Value v = lchvm_pop(&ctx->data);
            v.u64 -= 1;
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_LESS_THAN:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = {0};

            v.u64 = b.i64 < a.i64 ? UINT64_MAX : 0;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_LSHIFT:
        {
            lchvm_Value u = lchvm_pop(&ctx->data);
            lchvm_Value x = lchvm_pop(&ctx->data);

            if(u.u64 >= 64){
                fprintf(stderr, "LSHIFT: shift count too large\n");
                abort();
            }

            lchvm_Value v = {0};

            v.u64 = x.u64 << u.u64;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_R_FETCH:
        {
            lchvm_Value a = lchvm_pop(&ctx->ret);

            lchvm_push(&ctx->ret, a);
            lchvm_push(&ctx->data, a);
        } break;
        case LCHVM_OP_ZERO_EQUALS:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value v = {0};

            v.u64 = (a.i64 == 0) ? UINT64_MAX : 0;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_ZERO_LESS:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value v = {0};

            v.u64 = (a.i64 < 0) ? UINT64_MAX : 0;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_STAR_SLASH_MOD:
        {
            lchvm_Value c = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value a = lchvm_pop(&ctx->data);

            if(c.i64 == 0){
                fprintf(stderr, "*/MOD: division by zero\n");
                abort();
            }

            __int128 product = (__int128)a.i64 * b.i64;

            __int128 rem = product % c.i64;
            __int128 quot = product / c.i64;

            if(quot > INT64_MAX || quot < INT64_MIN){
                fprintf(stderr, "*/MOD: quotient overflow\n");
                abort();
            }

            lchvm_Value v_rem = {0};
            lchvm_Value v_quot = {0};

            v_rem.i64 = (int64_t)rem;
            v_quot.i64 = (int64_t)quot;

            lchvm_push(&ctx->data, v_rem);
            lchvm_push(&ctx->data, v_quot);
        } break;
        case LCHVM_OP_EQU:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            b.i64 = b.i64 == a.i64 ? -1 : 0;

            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_INC:
        {
            lchvm_Value v = lchvm_pop(&ctx->data);
            v.u64 += 1;
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_MAX:
        {	
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            if(a.i64 > b.i64) b.i64 = a.i64;   
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_MIN:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            if(a.i64 < b.i64) b.i64 = a.i64;
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_BYE:
        {
            fprintf(stderr, "\n BYE!\n");
            exit(0);
        } break;
        case LCHVM_OP_TRAPARG:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            ctx->trap_arg = a.u64;
        } break;
        case LCHVM_OP_RETRAP:
        {
            if(ctx->trap_depth == 0){
                fprintf(stderr, "ERROR: Cannot retrap not trapped context!\n");
                abort();
            }

            ctx->trap_depth++;
            return ctx->trap(ctx);
        } break;
        case LCHVM_OP_EXECUTE:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            return lchvm_execute1(ctx, a.u64);
        } break;
        case LCHVM_OP_RET:
        {
            lchvm_Value a = lchvm_pop(&ctx->ret);
            ctx->pc = a.u64;
        } break;
        case LCHVM_OP_OVER:
        {
            if(ctx->data.size < 2){
                fprintf(stderr, "OVER: not enough values on the data stack!\n");
                abort();
            }	
            lchvm_Value x = ctx->data.data[ctx->data.size - 2];
            lchvm_push(&ctx->data, x);
        } break;
        case LCHVM_OP_DEP:
        {
            lchvm_Value v = { .u64 = (uint64_t)ctx->data.size};
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_RSHIFT:
        {
            lchvm_Value u = lchvm_pop(&ctx->data);
            lchvm_Value x = lchvm_pop(&ctx->data);

            if(u.u64 >= 64){
                fprintf(stderr, "RSHIFT: shift count to large!\n");
                abort();
            }

            x.u64 = x.u64 >> u.u64;
            lchvm_push(&ctx->data, x); 
        } break;
        case LCHVM_OP_NEG:
        {	
            lchvm_Value v = lchvm_pop(&ctx->data);
            v.i64 *= -1;
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_DIV:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            if(a.i64 == 0){
                fprintf(stderr, "ERROR: division by zero\n");
                abort();
            }

            b.i64 = b.i64 / a.i64;
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_DTR:
        {
            lchvm_Value x = lchvm_pop(&ctx->data);
            lchvm_push(&ctx->ret, x);
        } break;
        case LCHVM_OP_U_LESS_THAN:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_Value v = {0};
            v.u64 = b.u64 < a.u64 ? UINT64_MAX : 0;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_SPACES:
        {
            lchvm_Value n = lchvm_pop(&ctx->data);

            if(n.i64 > 0){
                for(int64_t i = 0; i < n.i64; i++){
                    putchar(' ');
                }
            }
        } break;
        case LCHVM_OP_S_TO_D:
        {
            lchvm_Value n = lchvm_pop(&ctx->data);

            lchvm_Value low = {0};
            lchvm_Value high = {0};

            low.i64 = n.i64;
            high.i64 = n.i64 < 0 ? -1 : 0;

            lchvm_push(&ctx->data, low);
            lchvm_push(&ctx->data, high);
        } break;
        case LCHVM_OP_INVERT:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value v = {0};

            v.u64 = ~a.u64;

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_FILL:
        {
            lchvm_Value c = lchvm_pop(&ctx->data);
            lchvm_Value u = lchvm_pop(&ctx->data);
            lchvm_Value addr = lchvm_pop(&ctx->data);

            if(u.u64 > ctx->allot.size ||
               addr.u64 > ctx->allot.size - u.u64){
                fprintf(stderr, "FILL: address out of bounds\n");
                abort();
            }

            for(uint64_t i = 0; i < u.u64; i++){
                ctx->allot.data[addr.u64 + i] = (uint8_t)c.u64;
            }
        } break;
        case LCHVM_OP_COUNT:
        {
            lchvm_Value addr = lchvm_pop(&ctx->data);

            if(addr.u64 >= ctx->allot.size){
                fprintf(stderr, "COUNT: address out of bounds\n");
                abort();
            }

            uint8_t length = ctx->allot.data[addr.u64];

            lchvm_Value c_addr = {0};
            lchvm_Value u = {0};

            c_addr.u64 = addr.u64 + 1;
            u.u64 = length;

            lchvm_push(&ctx->data, c_addr);
            lchvm_push(&ctx->data, u);
        } break;
        case LCHVM_OP_ALIGN:
        {
            size_t remainder = ctx->allot.size % 8;

            if(remainder != 0){
                size_t padding = 8 - remainder;
                lchvm_allot(&ctx->allot, padding);
            }
        } break;
        case LCHVM_OP_TWO_DUP:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            lchvm_push(&ctx->data, b);
            lchvm_push(&ctx->data, a);

            lchvm_push(&ctx->data, b);
            lchvm_push(&ctx->data, a);
        } break;
        case LCHVM_OP_TWO_STORE:
        {
            lchvm_Value addr = lchvm_pop(&ctx->data);
            lchvm_Value x2 = lchvm_pop(&ctx->data);
            lchvm_Value x1 = lchvm_pop(&ctx->data);

            if(addr.u64 > ctx->allot.size ||
               16 > ctx->allot.size - addr.u64){
                fprintf(stderr, "2!: address out of bounds\n");
                abort();
            }

            for(int i = 0; i < 8; i++){
                ctx->allot.data[addr.u64 + i] =
                    (x2.u64 >> (8 * (7 - i))) & 0xFF;

                ctx->allot.data[addr.u64 + 8 + i] =
                    (x1.u64 >> (8 * (7 - i))) & 0xFF;
            }
        } break;
        case LCHVM_OP_COMMA:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);

            size_t addr = ctx->allot.size;

            lchvm_allot(&ctx->allot, 8);

            for(int i = 0; i < 8; i++){
                ctx->allot.data[addr + i] =
                    (a.u64 >> (8 * (7 - i))) & 0xFF;
            }
        } break;
        case LCHVM_OP_2DROP:
        {
            lchvm_pop(&ctx->data);
            lchvm_pop(&ctx->data);
        } break;
        case LCHVM_OP_2SWAP:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);
            lchvm_Value c = lchvm_pop(&ctx->data);
            lchvm_Value d = lchvm_pop(&ctx->data);

            lchvm_push(&ctx->data, b);
            lchvm_push(&ctx->data, a);
            lchvm_push(&ctx->data, d);
            lchvm_push(&ctx->data, c);
        } break;
        case LCHVM_OP_2OVER:
        {
            if(ctx->data.size < 4){
                fprintf(stderr, "2OVER: too few values on data stack!\n");
                abort();
            }

            lchvm_Value a = ctx->data.data[ctx->data.size - 3];
            lchvm_Value b = ctx->data.data[ctx->data.size - 4];

            lchvm_push(&ctx->data, a);
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_CPY_BDY:
        {
            if(ctx->trap_depth == 0){
                fprintf(stderr, "ERROR: Cannot copy body outside of trap!\n");
                abort();
            }

            if(ctx->pc == 0){
                fprintf(stderr, "ERROR: Cannot copy body outside of execution!\n");
                abort();
            }

            lchvm_Value a = lchvm_pop(&ctx->data);
            uint64_t target = a.u64;
            uint64_t op = 0;
            do {
                int err = si_fetch(ctx, &op);
                if(err != LCHVM_EXIT_SUCCESS) return err;

                if(target + 8 >= ctx->allot.size){
                    lchvm_allot(&ctx->allot, 8);
                }

                for(int i = 0; i < 8; i++){
                    ctx->allot.data[target + i] = (op >> (8*(7 - i))) & 0xFF;
                }

                target += 8;
            } while(op != LCHVM_OP_RET);

            ctx->pc -= 8;
        } break;
	    case LCHVM_OP_CHARS:
	        break;
        case LCHVM_OP_BODY:
        {
            lchvm_Value v = lchvm_pop(&ctx->data);
            v.u64 &= 0xFFFFFFFF;
            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_QUIT:
        {
            ctx->ret.size = 0;
            ctx->pc = 0;
        } break;
        case LCHVM_OP_EXIT:
        {
            if(ctx->pc == 0){
                fprintf(stderr, "\n EXIT!\n");
                exit(0);
            }

            lchvm_Value v = lchvm_pop(&ctx->ret);
            ctx->pc = v.u64;
        } break;
        case LCHVM_OP_QDUP:
        {
            if(ctx->data.size == 0){
                fprintf(stderr, "ERROR: Stack underflow!\n");
                abort();
            }
          
            lchvm_Value v = ctx->data.data[ctx->data.size - 1];

            if(v.u64 != 0){
                lchvm_push(&ctx->data, v);
            }
        } break;
        case LCHVM_OP_ABS:
        {	
            lchvm_Value v = lchvm_pop(&ctx->data);

            if(v.i64 < 0){
                v.i64 *= -1;
            }

            lchvm_push(&ctx->data, v);
        } break;
        case LCHVM_OP_AND:
        {
            lchvm_Value a = lchvm_pop(&ctx->data);
            lchvm_Value b = lchvm_pop(&ctx->data);

            b.u64 &= a.u64;
            lchvm_push(&ctx->data, b);
        } break;
        case LCHVM_OP_BL:
        {
            lchvm_Value v = {.u64 = 32};
            lchvm_push(&ctx->data, v);	
        } break;
        default:
            fprintf(stderr, "ERROR: Unknown code: 0x%016lX\n", op);
            return LCHVM_EXIT_ERROR_CODE;
    }

    return LCHVM_EXIT_SUCCESS;
}

static inline int si_fetch(lchvm_Context* ctx, uint64_t* op){
    uint64_t o = 0;

    if(ctx->pc + 8 > ctx->allot.size){
        fprintf(stderr, "ERROR: Failed to fetch instruction: 0x%016lX\n", ctx->pc);
        return LCHVM_EXIT_ERROR_FETCH;
    }

    for(int i = 0; i < 8; i++){
        o = (o << 8) | ctx->allot.data[ctx->pc + i];
    }

    ctx->pc += 8;

    *op = o;

    return LCHVM_EXIT_SUCCESS;
}
