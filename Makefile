# ========================================================================
#  ProcessFramework Makefile (GCC/MinGW)
#
#  使用方法:
#    make              - 编译所有示例和测试
#    make test         - 编译并运行测试
#    make clean        - 清理编译输出
#    make blink        - 仅编译LED闪烁示例
# ========================================================================

# 编译器和工具
CC       = gcc
RM       = rm -f
MKDIR    = mkdir -p

# 目录
CORE_DIR = core
PLAT_DIR = platform
TEST_DIR = tests
EXAMPLE_DIR = examples
BUILD_DIR   = build

# 头文件路径
INCLUDES = -I$(CORE_DIR) -I$(PLAT_DIR)

# 编译选项
CFLAGS  = -Wall -Wextra -Wno-unused-parameter -std=c99 -O2 $(INCLUDES)
LDFLAGS =

# 平台适配文件 (Windows)
PLATFORM_SRC = $(PLAT_DIR)/pf_port_win32.c

# 核心源文件
CORE_SRCS = $(CORE_DIR)/pf_mem.c \
            $(CORE_DIR)/pf_process.c \
            $(CORE_DIR)/pf_scheduler.c \
            $(CORE_DIR)/pf_event.c \
            $(CORE_DIR)/pf_param.c \
            $(CORE_DIR)/pf_timer.c

# 目标文件
CORE_OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(notdir $(CORE_SRCS)))
PLAT_OBJ  = $(BUILD_DIR)/pf_port_win32.o

# ========================================================================
#  编译目标
# ========================================================================

.PHONY: all clean test blink button door_monitor locator_main

all: blink button door_monitor locator_main test_core

# 创建构建目录
$(BUILD_DIR):
	$(MKDIR) $(BUILD_DIR)

# 编译核心目标文件
$(BUILD_DIR)/%.o: $(CORE_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 编译平台适配
$(BUILD_DIR)/pf_port_win32.o: $(PLAT_DIR)/pf_port_win32.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 编译示例
$(BUILD_DIR)/%.o: $(EXAMPLE_DIR)/basic/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%_int.o: $(EXAMPLE_DIR)/intermediate/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%_adv.o: $(EXAMPLE_DIR)/advanced/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%_test.o: $(TEST_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# LED闪烁
blink: $(BUILD_DIR)/blink.exe

$(BUILD_DIR)/blink.exe: $(BUILD_DIR)/blink.o $(CORE_OBJS) $(PLAT_OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/blink.o: $(EXAMPLE_DIR)/basic/blink.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 按键消抖
button: $(BUILD_DIR)/button.exe

$(BUILD_DIR)/button.exe: $(BUILD_DIR)/button.o $(CORE_OBJS) $(PLAT_OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/button.o: $(EXAMPLE_DIR)/basic/button.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 门监控
door_monitor: $(BUILD_DIR)/door_monitor.exe

$(BUILD_DIR)/door_monitor.exe: $(BUILD_DIR)/door_monitor.o $(CORE_OBJS) $(PLAT_OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/door_monitor.o: $(EXAMPLE_DIR)/intermediate/door_monitor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 定位器
locator_main: $(BUILD_DIR)/locator_main.exe

$(BUILD_DIR)/locator_main.exe: $(BUILD_DIR)/locator_main.o $(CORE_OBJS) $(PLAT_OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/locator_main.o: $(EXAMPLE_DIR)/advanced/locator_main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 单元测试
test_core: $(BUILD_DIR)/test_core.exe

$(BUILD_DIR)/test_core.exe: $(BUILD_DIR)/test_core.o $(CORE_OBJS) $(PLAT_OBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/test_core.o: $(TEST_DIR)/test_core.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# 运行测试
test: test_core
	./$(BUILD_DIR)/test_core.exe

# 清理
clean:
	$(RM) -r $(BUILD_DIR)
