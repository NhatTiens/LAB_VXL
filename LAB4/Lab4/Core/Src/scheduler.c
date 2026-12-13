#include "scheduler.h"
#include <stddef.h>


typedef struct {
    void (*function)(void);
    uint32_t id;
    uint32_t deadline;
    uint32_t period;    // 0 = one-shot, otherwise period in ticks
} SCH_Task;

static SCH_Task tasks[SCH_MAX_TASKS];
static volatile uint32_t tick = 0;
static uint32_t nextID = 1;

void SCH_Init(void)
{
    tick = 0;
    nextID = 1;
    for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
        tasks[i].function = NULL;
        tasks[i].id = 0;
        tasks[i].deadline = 0;
        tasks[i].period = 0;
    }
}

void SCH_Update(void)
{
    tick++;
}

uint32_t get_time(void)
{
    return tick * SCH_TICK_MS;
}

uint32_t SCH_Add_Task(void (*function)(void), uint32_t delay, uint32_t period)
{
    if (function == NULL) return SCH_INVALID_TASK_ID;

    for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
        if (tasks[i].function == NULL) {
            // Milliseconds -> ticks; round up to nearest 10 ms.
            uint32_t delayTicks = delay / SCH_TICK_MS + (delay % SCH_TICK_MS != 0);
            uint32_t periodTicks = period / SCH_TICK_MS + (period % SCH_TICK_MS != 0);
            // Signed tick comparisons are valid for intervals < 2^31 ticks.
            if (delayTicks >= 0x80000000UL || periodTicks >= 0x80000000UL)
                return SCH_INVALID_TASK_ID;

            uint32_t id = nextID++;
            if (id == SCH_INVALID_TASK_ID) id = nextID++;
            tasks[i].function = function;
            tasks[i].id = id;
            tasks[i].deadline = tick + delayTicks;
            tasks[i].period = periodTicks;
            return id;
        }
    }
    return SCH_INVALID_TASK_ID; // task array full
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    if (taskID == SCH_INVALID_TASK_ID) return 0;
    for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
        if (tasks[i].function != NULL && tasks[i].id == taskID) {
            tasks[i].function = NULL; // Free slot; no array shifting
            tasks[i].id = 0;
            return 1;
        }
    }
    return 0;
}

void SCH_Dispatch_Tasks(void)
{
    while (1) {
        uint32_t now = tick;
        int8_t selected = -1;

        // Select earliest due task; ties keep original slot order.
        for (uint8_t i = 0; i < SCH_MAX_TASKS; i++) {
            if (tasks[i].function == NULL) continue;
            if ((int32_t)(now - tasks[i].deadline) < 0) continue;
            if (selected < 0 ||
                (int32_t)(tasks[i].deadline - tasks[(uint8_t)selected].deadline) < 0)
                selected = (int8_t)i;
        }
        if (selected < 0) return;

        SCH_Task *task = &tasks[(uint8_t)selected];
        void (*callback)(void) = task->function;
        if (task->period == 0) {
            task->function = NULL; // One-shot runs only once
            task->id = 0;
        } else {
            // Next deadline is based on the previous deadline, not
            // callback completion time; skip missed periods if needed.
            uint32_t next = task->deadline + task->period;
            if ((int32_t)(now - next) >= 0)
                next += ((now - next) / task->period + 1U) * task->period;
            task->deadline = next;
        }
        callback(); // Run outside interrupt (cooperative)
    }
}
