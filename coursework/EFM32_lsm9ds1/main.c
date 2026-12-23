
#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOSConfig.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "croutine.h"

#include "em_chip.h"
#include "bsp.h"
#include "bsp_trace.h"

#include "bsp_i2c.h"

//include the registers for the LSM9DS1
#include "src/LSM9DS1_Registers.h"

#define STACK_SIZE_FOR_TASK    (configMINIMAL_STACK_SIZE + 10)
#define TASK_PRIORITY          (tskIDLE_PRIORITY + 1)

/***************************************************************************//**
 * @brief Simple task which is blinking led
 * @param *pParameters pointer to parameters passed to the function
 ******************************************************************************/
struct my_struct{
	int led;
	int delay;
};
struct my_struct s0;
struct my_struct s1;
#define ACCEL_ADDR 0xD6
/* STATUS_REG (0x17) bit 0: accelerometer new data available (XLDA). */
#define STATUS_XLDA 0x01
QueueHandle_t queue;

void LedBlink(void* param)
{
  //int delay_ms = *((int*)param);
  struct my_struct s = *((struct my_struct*)param);
  int delay_ms = s.delay;
  int led = s.led;
  const portTickType delay = pdMS_TO_TICKS(delay_ms);  //500 ms -> ticks
  for (;; ) {
    BSP_LedToggle(led);
    //printf("led=%d\n", led);
    vTaskDelay(delay);
  }
}

static void ReadAccelerometre(void *pParameters)
{
  QueueHandle_t queue = *((QueueHandle_t *) pParameters);
  const portTickType delay = pdMS_TO_TICKS(500);


  BSP_I2C_Init(ACCEL_ADDR);

  int count = 0;
  uint8_t default_data, x_h_xl_data, x_l_xl_data, status_data;
  int16_t x_xl_data;

  //WHO_AM_I_XG: default register for accelerometer and gyroscope.
  BSP_I2C_ReadRegister(WHO_AM_I_XG, &default_data);


  xQueueSend(queue, &count, 0);
  BSP_LedToggle(1);
  // The value we should read is: 104. (WHO_AM_I_AG_RSP)
  printf("Task 1. Value = %d. Correct = %d\n", default_data, default_data==WHO_AM_I_AG_RSP);
  if(default_data!=WHO_AM_I_AG_RSP)
	  return;
  BSP_I2C_WriteRegister(CTRL_REG6_XL, 0xA0);
  //0xA0 = 0b10100000.
  //	- (101). Output data rate: 476 Hz
  //	- (00). Accelerometer full-scale: 2g. High sensibility
  //	- (0). Bandwidth selection
  //	- (00). Anti-aliasing filter bandwidth: : 408 Hz
  for (;; ) {
	  BSP_I2C_ReadRegister(STATUS_REG_0, &status_data);
	  /* Wait only while XLDA is set, and re-read STATUS_REG after each
	   * sample. The previous loop tested the whole status byte and never
	   * refreshed it, so a non-zero value could spin forever. */
	  while (status_data & STATUS_XLDA) {
		  BSP_I2C_ReadRegister(OUT_X_H_XL, &x_h_xl_data);
		  BSP_I2C_ReadRegister(OUT_X_L_XL, &x_l_xl_data);
		  x_xl_data = (x_h_xl_data << 8) | x_l_xl_data;
		  //xQueueSend(queue, &count, 0);

		  printf("Value = %d.\n", x_xl_data/180);
		  BSP_I2C_ReadRegister(STATUS_REG_0, &status_data);
	  }
    vTaskDelay(delay);
  }
}

/***************************************************************************//**
 * @brief  Main function
 ******************************************************************************/
int main(void)
{
  /* Chip errata */
  CHIP_Init();
  /* If first word of user data page is non-zero, enable Energy Profiler trace */
  BSP_TraceProfilerSetup();

  /* Initialize LED driver */
  BSP_LedsInit();
  /* Setting state of leds*/
  BSP_LedSet(0);
  BSP_LedSet(1);

  //Accelerometer. Read addr: 0xD5. Write addr: 0xD4
  //Magnetic Read addr: 39. Write addr: 38
  //BSP_I2C_Init(0xD5);

  //int my_param = 500;
  s0.led = 0;
  s0.delay = 500;
  s1.led = 1;
  s1.delay = 1000;

  //int led_1 = 1;
  queue = xQueueCreate(10, sizeof(int));
  /*Create two task for blinking leds*/
  xTaskCreate(LedBlink, (const char *) "LedBlink1", STACK_SIZE_FOR_TASK, &s0, TASK_PRIORITY, NULL); //"LedBlink1" name of the task
  xTaskCreate(LedBlink, (const char *) "LedBlink2", STACK_SIZE_FOR_TASK, &s1, TASK_PRIORITY, NULL); //"LedBlink1" name of the task
  xTaskCreate(ReadAccelerometre, (const char *) "ReadAccelerometre", STACK_SIZE_FOR_TASK, &queue, TASK_PRIORITY, NULL);

  /*Start FreeRTOS Scheduler*/
  vTaskStartScheduler();

  return 0;
}
