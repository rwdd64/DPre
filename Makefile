CFLAGS=-Wall -ggdb -fPIC

BIN_DIR=bin
OBJ_DIR=obj

FILES=$(wildcard *.c)
OBJS=$(addprefix $(OBJ_DIR)/,$(FILES:.c=.o))

.PHONY: all static shared
all: static shared
static: $(BIN_DIR)/libdpre.a
shared: $(BIN_DIR)/libdpre.so

$(OBJS): $(OBJ_DIR)/%.o : %.c
	@mkdir -p $(@D)
	$(CC) -o $@ $(CFLAGS) -c $?

$(BIN_DIR)/libdpre.so: $(OBJS)
	@mkdir -p $(@D)
	$(CC) -o $@ $(LDFLAGS) -shared $?

$(BIN_DIR)/libdpre.a: $(OBJS)
	@mkdir -p $(@D)
	$(AR) r $@ $?
