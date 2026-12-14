#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "extensions.h"
#include "signal_tools.h"

typedef struct { uint32_t ms; uint16_t raw; } Sample;
static StaticTask_t tasks[2];
static StackType_t stacks[2][320];
static StaticQueue_t control;
static uint8_t storage[4 * sizeof(Sample)];
static QueueHandle_t samples;

extern void SysTick_Handler(void);
void vApplicationTickHook(void) { SysTick_Handler(); }

static void sampler(void *unused) {
    (void)unused;
    if (!adc_begin()) fault("ERR ADC init");
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        Sample s = {millis(), adc_or_stop()};
        if (!xQueueSend(samples, &s, 0)) led_set(true);
        xTaskDelayUntil(&wake, pdMS_TO_TICKS(100));
    }
}
static void reporter(void *unused) {
    (void)unused;
    Sample s;
    serial_write("ms,raw,mv\r\n");
    for (;;) {
        if (xQueueReceive(samples, &s, portMAX_DELAY))
            serial_sample(s.ms, s.raw, to_mv(s.raw, VREF_MV));
    }
}

int main(void) {
    board_init();
    serial_init();
    samples = xQueueCreateStatic(4, sizeof(Sample), storage, &control);
    if (samples &&
        xTaskCreateStatic(sampler, "adc", 320, NULL, 2, stacks[0], &tasks[0]) &&
        xTaskCreateStatic(reporter, "uart", 320, NULL, 1, stacks[1], &tasks[1]))
        vTaskStartScheduler();
    led_set(true);
    for (;;) {}
}
