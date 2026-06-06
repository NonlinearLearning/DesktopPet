#ifndef FREERTOS_PORT_ADAPTER_H
#define FREERTOS_PORT_ADAPTER_H

void freertos_svc_handler(void);
void freertos_pendsv_handler(void);
void freertos_systick_handler(void);
void freertos_malloc_failed_hook(void);
void freertos_stack_overflow_hook(void *task, char *task_name);
void freertos_assert_trap(void);

#endif /* FREERTOS_PORT_ADAPTER_H */
