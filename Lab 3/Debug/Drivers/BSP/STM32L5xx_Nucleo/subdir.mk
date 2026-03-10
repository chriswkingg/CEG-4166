################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.c 

OBJS += \
./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.o 

C_DEPS += \
./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.o: C:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.c Drivers/BSP/STM32L5xx_Nucleo/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_NUCLEO_64 -DUSE_HAL_DRIVER -DSTM32L552xx -c -I../Core/Inc -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/STM32L5xx_HAL_Driver/Inc -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/STM32L5xx_HAL_Driver/Inc/Legacy -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/BSP/STM32L5xx_Nucleo -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/CMSIS/Device/ST/STM32L5xx/Include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/CMSIS/Include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure -I../Drivers/STM32L5xx_HAL_Driver/Inc -I../Drivers/STM32L5xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure -I../Drivers/BSP/STM32L5xx_Nucleo -I../Drivers/CMSIS/Device/ST/STM32L5xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-BSP-2f-STM32L5xx_Nucleo

clean-Drivers-2f-BSP-2f-STM32L5xx_Nucleo:
	-$(RM) ./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.cyclo ./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.d ./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.o ./Drivers/BSP/STM32L5xx_Nucleo/stm32l5xx_nucleo.su

.PHONY: clean-Drivers-2f-BSP-2f-STM32L5xx_Nucleo

