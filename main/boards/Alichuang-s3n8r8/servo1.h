#include "mcp_server.h"
#include <esp_log.h>
#include <gpio_num.h>
#include <gpio.h>
#include <esp_err.h>
#include <ledc.h>

#define TAG "舵机1事件："

class Servo1
{ // 1. 类名改成 Green_Lamp
private:
    bool power_ = false;
    gpio_num_t pwm_gpio_num_;
    gpio_num_t led_gpio_num_;

public:
    explicit Servo1(gpio_num_t pwm_gpio_num, gpio_num_t led_gpio_num) : pwm_gpio_num_(pwm_gpio_num), led_gpio_num_(led_gpio_num)
    {
        ledc_timer_config_t cfg = {
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .duty_resolution = LEDC_TIMER_BIT_MAX,
            .timer_num = LEDC_TIMER_MAX,
            .freq_hz = 50, // 50Hz for servos
            .clk_cfg = LEDC_AUTO_CLK,
            .deconfigure = 0,
        };
        ledc_timer_config(&cfg);
        ledc_channel_config_t ch_cfg = {
            .gpio_num = pwm_gpio_num_,
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = LEDC_CHANNEL_0,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER_0,
            .duty = 0,
            .hpoint = 0,
        };
        ledc_channel_config(&ch_cfg);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
        // 初始化为低电平

        // led灯
        gpio_config_t led_cfg = {
            .pin_bit_mask = (1ULL << led_gpio_num_),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&led_cfg));
        gpio_set_level(led_gpio_num_, 0); // 初始化为低电平

        /* 2. 把 MCP 工具名改成舵机1相关 */

        auto &server = McpServer::GetInstance();
        server.AddTool("舵机1.获取开关状态", "返回舵机1的开/关状态", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                           ESP_LOGW(TAG, "获取到了舵机1的当前状态，当前状态为%s", power_ ? "开" : "关");            // 日志记录
                           return power_ ? "{\"灯光状态：\":舵机1是开着的！}" : "{\"灯光状态：\":舵机1是关着的！}"; // 返回状态
                       });

        server.AddTool("舵机1.打开", "打开舵机1", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                           power_ = true;
                           ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 100);
                           ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
                           gpio_set_level(led_gpio_num_, 1); // 设置为高电平
                           ESP_LOGW(TAG, "已打开舵机1！");   // 日志记录
                           return true;                      // 返回告诉小智执行成功！
                       });

        server.AddTool("舵机1.关闭", "关闭舵机1", // 工具名称   , 工具描述
                       PropertyList(), [this](const PropertyList &)
                       {
                           power_ = false;
                           gpio_set_level(gpio_num_, 0);   // 设置为低电平
                           ESP_LOGW(TAG, "已关闭舵机1！"); // 日志记录
                           return true;                    // 返回告诉小智执行成功！
                       });
    }
};
