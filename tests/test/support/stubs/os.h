/**
 * @file os.h
 * @brief Mockable stub for os.h — declares functions CMock can intercept.
 */

#ifndef OS_H
#define OS_H

#include "type.h"

void os_alarm(void);
void os_sleep(void);
void os_power_off(void);
void os_reset(void);

#endif /* OS_H */
