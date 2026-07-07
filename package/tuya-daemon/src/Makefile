LIB_DIR:=$(HOME)/tuya-iot-core-sdk/build/lib
SRC_DIR:=./src
BUILD_DIR:=./build

RM:=rm -rf

CFLAGS:=-g -Wall -Wextra
INCLUDES:=-I./include

LDFLAGS:=-llink_core -lmiddleware_implementation -lplatform_port -lutils_modules -lubus -lubox -lblobmsg_json -luci

SRC:=$(wildcard $(SRC_DIR)/*.c)
OBJ:=$(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRC))


BIN:=tuya-cloud-daemon

.PHONY: clean all src libs 

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(CFLAGS) $(INCLUDES) -c $< -o $@

.PHONY: clean
clean:
	$(RM) $(BUILD_DIR) $(BIN) 



