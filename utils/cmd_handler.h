#ifndef CMD_HANDLER_H
#define CMD_HANDLER_H
#include "stm32f10x.h"

typedef void (*cmd_handler_t)(int argc, char *argv[]);

typedef struct {
    const char *name;       // 命令名
    cmd_handler_t handler;  // 处理函数
    const char *help;       // 帮助信息（可选）
} cmd_entry_t;

// 全局变量
extern cmd_entry_t cmd_table[];

void handle_cmd(char *cmd);

#endif
