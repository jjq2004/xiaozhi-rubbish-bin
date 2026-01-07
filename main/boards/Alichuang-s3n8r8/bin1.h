#include "mcp_server.h"
#include <esp_log.h>
#include <driver/gpio.h>
#include "config.h"

#define TAG "可回收垃圾桶事件："

class kehuishou_bin
{ // 1. 类名改成 kehuishou_bin
private:
    bool power_ = false;
    gpio_num_t gpio_num_;

public:
    explicit kehuishou_bin(gpio_num_t gpio_num) : gpio_num_(gpio_num)
    {
        gpio_input_enable(BIN1_IN); // 启用 GPIO 输入功能
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << gpio_num_),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&cfg));
        gpio_set_level(gpio_num_, 0); // 初始化为低电平

        /* 2. 把 MCP 工具名改成可回收垃圾桶相关 */

        auto &server = McpServer::GetInstance();
        server.AddTool("可回收垃圾桶.获取开关状态", "返回可回收垃圾桶的开/关状态", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                        power_ = gpio_get_level(BIN1_IN); // 读取 GPIO 输入电平
                           ESP_LOGW(TAG, "获取到了可回收垃圾桶的当前状态，当前状态为%s", power_ ? "开" : "关");                                   // 日志记录
                           return power_ ? "{\"可回收垃圾桶状态：\":可回收垃圾桶是开着的！}" : "{\"可回收垃圾桶状态：\":可回收垃圾桶是关着的！}"; // 返回状态
                       });

        server.AddTool("可回收垃圾桶.打开", "打开可回收垃圾桶", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                           power_ = true;
                           gpio_set_level(gpio_num_, 1);          // 设置为高电平
                           ESP_LOGW(TAG, "已打开可回收垃圾桶！"); // 日志记录
                           return true;                           // 返回告诉小智执行成功！
                       });

        server.AddTool("可回收垃圾桶.关闭", "关闭可回收垃圾桶", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                           power_ = false;
                           gpio_set_level(gpio_num_, 0);          // 设置为低电平
                           ESP_LOGW(TAG, "已关闭可回收垃圾桶！"); // 日志记录
                           return true;                           // 返回告诉小智执行成功！
                       });
    }
};
