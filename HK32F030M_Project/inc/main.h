/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************

  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H
	

#define LED_M_ON()   GPIO_SetBits(GPIOD,GPIO_Pin_1)
#define LED_M_OFF()  GPIO_ResetBits(GPIOD,GPIO_Pin_1)

#define OUT_ON()     GPIO_SetBits(GPIOD,GPIO_Pin_4)
#define OUT_OFF()    GPIO_ResetBits(GPIOD,GPIO_Pin_4)

#define KEY3_STAT()   GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_4)
#define KEY1_STAT()   GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_3)
#define KEY2_STAT()   GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_4)
#define LED_M_STAT()  GPIO_ReadOutputDataBit(GPIOD,GPIO_Pin_1)

#define Pos 0   //Positive display
#define Rev 1		//Reverse display


#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

