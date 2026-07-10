SRC_DIR:=./src
BUILD_DIR:=./build
LIB_DIR:=./lib

RM:=rm -rf

CFLAGS:=-g -Wall
INCLUDES:=-I./include -I$(LIB_DIR)

LDFLAGS:= 

LDLIBS:= -lblobmsg_json -lubox -lubus -lserialport

SRC:=$(wildcard $(SRC_DIR)/*.c)
OBJ:=$(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRC))


LIB_SRC:=$(wildcard $(LIB_DIR)/*.c)
LIB_OBJ:=$(patsubst $(LIB_DIR)/%.c, $(BUILD_DIR)/lib/%.o, $(LIB_SRC))


BIN:=esp-ubus

.PHONY: clean all src libs 

all: $(BIN)

$(BIN): $(OBJ) $(LIB_OBJ)
	$(CC) $(LDFLAGS) $(CFLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@


$(BUILD_DIR)/lib/%.o: $(LIB_DIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

.PHONY: clean
clean:
	$(RM) $(BUILD_DIR) $(BIN) 



