################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.c 

OBJS += \
./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.o 

C_DEPS += \
./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/%.o Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/%.su Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/%.cyclo: ../Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/%.c Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m33 -std=gnu11 -g3 -DDEBUG -DUSE_NUCLEO_64 -DUSE_HAL_DRIVER -DSTM32L552xx -c -I../Core/Inc -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/STM32L5xx_HAL_Driver/Inc -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/STM32L5xx_HAL_Driver/Inc/Legacy -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/BSP/STM32L5xx_Nucleo -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/CMSIS/Device/ST/STM32L5xx/Include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Drivers/CMSIS/Include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/include -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -IC:/Users/cking028/STM32Cube/Repository/STM32Cube_FW_L5_V1.5.1/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM33_NTZ/non_secure -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers-2f-CMSIS-2f-Device-2f-ST-2f-STM32L5xx-2f-Source-2f-Templates

clean-Drivers-2f-CMSIS-2f-Device-2f-ST-2f-STM32L5xx-2f-Source-2f-Templates:
	-$(RM) ./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.cyclo ./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.d ./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.o ./Drivers/CMSIS/Device/ST/STM32L5xx/Source/Templates/system_stm32l5xx.su

.PHONY: clean-Drivers-2f-CMSIS-2f-Device-2f-ST-2f-STM32L5xx-2f-Source-2f-Templates

