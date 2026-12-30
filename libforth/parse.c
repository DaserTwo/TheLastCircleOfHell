#include <forth/forth.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

forth_Token forth_get_word(forth_Context* ctx, int base){
    assert(ctx);

    if(base < 2 || base > 36){
        fprintf(stderr, "WARNING: Bad BASE: %d\n", base);
        base = 10;
    }

    forth_reset(ctx);

    forth_Token tok = {
        .type = FORTH_TT_NONE,
        .value = 0
    };

    const char* in = ctx->input;

    if(!in)
        return tok;

    while(*in && isspace(*in)){
        in++;
    }

    if(!*in){
        ctx->input = NULL;
        return tok;
    }

    tok.type = FORTH_TT_NUMBER;

    int is_number = 0;

    int sign = 1;
    uint64_t value = 0;

    if(*in == '\''){
        is_number = -1;

        forth_put(ctx, *in);
        in++;
        if(*in && !isspace(*in)){
            char ch = *in;
            forth_put(ctx, ch);
            in++;
            if(*in == '\''){
                forth_put(ctx, *in);
                in++;
                if(!*in || isspace(*in)){
                    is_number = 1;
                    value = ch;
                }
            }
        }
    }

    if(*in == '#'){
        forth_put(ctx, *in);
        base = 10;
        in++;
    } else if(*in == '$'){
        forth_put(ctx, *in);
        base = 16;
        in++;
    } else if(*in == '%'){
        forth_put(ctx, *in);
        base = 2;
        in++;
    }

    if(*in == '-'){
        forth_put(ctx, *in);
        sign = -1;
        in++;
    } else if(*in == '+'){
        forth_put(ctx, *in);
        in++;
    }

    while(*in && !isspace(*in)){
        char ch =*in;
        in++;
        
        if(ch >= 'a' && ch <= 'z')
            ch = ch - 'a' + 'A';

        forth_put(ctx, ch);

        if(is_number < 0)
            continue;

        if((base <= 10 && ch >= '0' && ch <= '0' + base - 1) || (base > 10 && ch >= '0' && ch <= '9')){
            value = value * base + ch - '0';
            is_number = 1;
        } else if(base > 10 && ch >= 'A' && ch <= 'A' + base - 11){
            value = value * base + ch - 'A' + 10;
            is_number = 1;
        } else {
            is_number = -1;
        }
    }

    if(is_number != 1)
        tok.type = FORTH_TT_WORD;
    else
        tok.value = value * sign;

    ctx->input = in;

    return tok;
}

void forth_get_quote(forth_Context* ctx){
    assert(ctx);

    forth_reset(ctx);

    const char* in = ctx->input;

    if(!in || !*in){
        fprintf(stderr, "ERROR: Failed to parse a quote sequence, no input.\n");
        abort();
    }

    if(isspace(*in))
        in++;
    
    while(*in && *in != '\"'){
        forth_put(ctx, *in);
        in++;
    }

    if(*in != '\"'){
        fprintf(stderr, "ERROR: Failed to parse a quote sequence, no ending quote.\n");
        abort();
    }

    in++;

    ctx->input = in;
}
