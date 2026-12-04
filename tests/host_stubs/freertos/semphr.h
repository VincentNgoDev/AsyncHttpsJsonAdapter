#pragma once
#include "FreeRTOS.h"
struct StaticSemaphore_t { void* opaque; };
struct HostSemaphoreState;
using SemaphoreHandle_t = HostSemaphoreState*;
SemaphoreHandle_t xSemaphoreCreateMutexStatic(StaticSemaphore_t* storage);
SemaphoreHandle_t xSemaphoreCreateCountingWithCaps(UBaseType_t maximum, UBaseType_t initial, uint32_t capabilities);
BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t timeout);
BaseType_t xSemaphoreGive(SemaphoreHandle_t semaphore);
BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t semaphore, BaseType_t* higherPriorityTaskWoken);
void vSemaphoreDelete(SemaphoreHandle_t semaphore);
void vSemaphoreDeleteWithCaps(SemaphoreHandle_t semaphore);
