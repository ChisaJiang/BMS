#include "app_task.h"

void test_task(void *arg);
TaskHandle_t test_taskhandle;
#define TEST_TASK_NAME          "test_task"
#define TEST_TASK_STACK_SIZE    128
#define TEST_TASK_PRIORITY      2

void app_init(void)
{
    HAL_Delay(400);     // 保持供电稳定
    bsp_oled_init();    // 初始化OLED

}

void app_star_all_task(void)
{
    app_init();
    xTaskCreate(test_task, TEST_TASK_NAME, TEST_TASK_STACK_SIZE, NULL, TEST_TASK_PRIORITY, &test_taskhandle);
    vTaskStartScheduler();
}

void test_task(void *arg)
{
    printf("test task star...\n");
    bsp_oled_clear();
    bsp_oled_show_string(0, 0, "test task star...", 16, 1);
    bsp_oled_refresh(); 
    while(1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        vTaskDelay(100);
    }
}
