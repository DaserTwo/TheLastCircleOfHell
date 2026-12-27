BUILD ?= build
FLAGS ?= -Wall -Wextra -Iinclude

ifdef DEBUG
	FLAGS += -DDEBUG -ggdb
endif

ifdef RELEASE
	FLAGS += -DNODEBUG -O3
endif

dirs := $(BUILD)/obj/libforth $(BUILD)/obj/liblchvm $(BUILD)/obj/lch

src := $(wildcard libforth/*.c) $(wildcard liblchvm/*.c) $(wildcard lch/*.c)

.PHONY: all
all: $(dirs) $(BUILD)/libforth.a $(BUILD)/liblchvm.a $(BUILD)/lch

.PHONY: clean
clean:
	$(RM) -vr $(BUILD)

$(dirs):
	mkdir -p $@

$(BUILD)/lch: $(patsubst %.c, $(BUILD)/obj/%.o, $(filter lch/%, $(src))) $(BUILD)/libforth.a $(BUILD)/liblchvm.a
	$(CC) $(FLAGS) -o $@ $^

$(BUILD)/libforth.a: $(patsubst %.c, $(BUILD)/obj/%.o, $(filter libforth/%, $(src)))
	$(AR) rcs $@ $^

$(BUILD)/liblchvm.a: $(patsubst %.c, $(BUILD)/obj/%.o, $(filter liblchvm/%, $(src)))
	$(AR) rcs $@ $^

$(BUILD)/obj/%.o: %.c
	$(CC) -c $(FLAGS) -o $@ $<
