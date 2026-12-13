#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#define SCH_TICK_MS          10U
#define SCH_MAX_TASKS       12U
#define SCH_INVALID_TASK_ID 0U

void SCH_Init(void);
void SCH_Update(void);             // TIM2 interrupt: every 10 ms
void SCH_Dispatch_Tasks(void);    // Call in main while(1)
uint32_t SCH_Add_Task(void (*function)(void), uint32_t delay, uint32_t period);
uint8_t SCH_Delete_Task(uint32_t taskID);
uint32_t get_time(void);         // Scheduler time in milliseconds

#endif
