#include "cmd_handler.h"
#include "stdio.h"
#include <string.h>
#include <stdlib.h>
#include "usart.h"
#include "app_motor.h"

// 私有函数
static void cmd_duty(int argc, char *argv[]);


// 定义全局变量
cmd_entry_t cmd_table[] = {
	{"cmd_duty",  cmd_duty,  "PWM <duty>    - set PWM duty (0-100)"},
	{NULL, NULL, NULL}  // 结束标记
};

void handle_cmd(char *cmd) {
    char *argv[8];
    int argc = 0;

    // 分割命令和参数
    char *token = strtok(cmd, "=");
    while (token != NULL && argc < 8) {
        argv[argc++] = token;
        token = strtok(NULL, "@");
    }

    if (argc == 0) return;

    // 在命令表中查找
    const cmd_entry_t *entry = cmd_table;
    while (entry->name != NULL) {
        if (strcmp(argv[0], entry->name) == 0) {
            entry->handler(argc, argv);
            return;
        }
        entry++;
    }

    // 未找到命令
		My_USART_Printf(USART1, "Unknown command: %s\r\n", argv[0]);
    My_USART_Printf(USART1, "Type HELP for available commands.\r\n");
}


void cmd_duty(int argc, char *argv[])
{
    if (argc < 2) {
        My_USART_Printf(USART1, "Usage: PWM <duty 0-100>\r\n");
        return;
    }
    float duty = strtof(argv[1], NULL);
    if (duty < 0 || duty > 100) {
        My_USART_Printf(USART1, "Error: duty must be 0-100\r\n");
        return;
    }
    // 设置 PWM 占空比（示例）
    app_motor_set(duty);
    My_USART_Printf(USART1, "duty set to %.2f\r\n", duty);
}
