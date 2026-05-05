# DP32G030 Linker Script - by x7890
ENTRY(main)
EXTERN(Default_Handler)
EXTERN(SysTick_Handler)
EXTERN(SVCall_Handler)

# Exported APIs
EXTERN(tick)
EXTERN(uart_buf)
EXTERN(delay)
EXTERN(KeyScan)
EXTERN(_IIC_Op)
EXTERN(_EEPROM_Op)
EXTERN(UART_Pull)
EXTERN(UART_Reply)
EXTERN(_LCD_Goto)
EXTERN(putch)
EXTERN(puts)

MEMORY {
    FLASH (rx): ORIGIN = 0x00000000, LENGTH = 8K
    SRAM (rwx): ORIGIN = 0x20000000, LENGTH = 16K
}

SECTIONS {
    .text : {
        LONG(ORIGIN(SRAM) + LENGTH(SRAM) - ALIGN(SIZEOF(.data), 4) - ALIGN(SIZEOF(.bss), 4)) # SP
        LONG(1 | main) # Reset
        LONG(1 | Default_Handler) # NMI
        LONG(1 | Default_Handler) # HardFault
        KEEP(*(.version)) # MemManage, BusFault, UsageFault Ignored
        # LONG(0); LONG(0); LONG(0); LONG(0); LONG(0); LONG(0); LONG(0)
        # . = 0x2C;
        LONG(1 | SVCall_Handler) # SV Call
        LONG(0) # Reserved for Debug
        LONG(0) # Reserved
        LONG(1 | Default_Handler) # PendSV
        LONG(1 | SysTick_Handler) # SysTick
        # LONG(1 | Default_Handler) # WWDT
        # LONG(1 | Default_Handler) # IWDT
        # LONG(1 | Default_Handler) # RTC
        # LONG(1 | Default_Handler) # DMA
        # LONG(1 | Default_Handler) # SARADC
        # LONG(1 | Default_Handler) # TIMER_BASE0
        # LONG(1 | Default_Handler) # TIMER_BASE1
        # LONG(1 | Default_Handler) # TIMER_PLUS0
        # LONG(1 | Default_Handler) # TIMER_PLUS1
        # LONG(1 | Default_Handler) # PWM_BASE0
        # LONG(1 | Default_Handler) # PWM_BASE1
        # LONG(1 | Default_Handler) # PWM_PLUS0
        # LONG(1 | Default_Handler) # PWM_PLUS1
        # LONG(1 | Default_Handler) # UART0
        # LONG(1 | Default_Handler) # UART1
        # LONG(1 | Default_Handler) # UART2
        # LONG(1 | Default_Handler) # SPI0
        # LONG(1 | Default_Handler) # SPI1
        # LONG(1 | Default_Handler) # IIC0
        # LONG(1 | Default_Handler) # IIC1
        # LONG(1 | Default_Handler) # CMP
        # LONG(1 | Default_Handler) # TIMER_BASE2
        # LONG(1 | Default_Handler) # GPIOA5
        # LONG(1 | Default_Handler) # GPIOA6
        # LONG(1 | Default_Handler) # GPIOA7
        # LONG(1 | Default_Handler) # GPIOB0
        # LONG(1 | Default_Handler) # GPIOB1
        # LONG(1 | Default_Handler) # GPIOC0
        # LONG(1 | Default_Handler) # GPIOC1
        # LONG(1 | Default_Handler) # GPIOA
        # LONG(1 | Default_Handler) # GPIOB
        # LONG(1 | Default_Handler) # GPIOC
        *(.text*)

        _apis = .;
        # SHORT(0xABCD) # For Test
        SHORT(tick)
        SHORT(uart_buf)
        SHORT(1 | delay)
        SHORT(1 | KeyScan)
        SHORT(1 | _IIC_Op)
        SHORT(1 | _EEPROM_Op)
        SHORT(1 | UART_Pull)
        SHORT(1 | UART_Reply)
        SHORT(1 | _LCD_Goto)
        SHORT(1 | putch)
        SHORT(1 | puts)
    } > FLASH

    .bss ORIGIN(SRAM) + LENGTH(SRAM) - ALIGN(SIZEOF(.data), 4) - ALIGN(SIZEOF(.bss), 4) (NOLOAD) : {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        . = ALIGN(4);
        _ebss = .;
    } > SRAM
    
    _sidata = LOADADDR(.data);
    .data ORIGIN(SRAM) + LENGTH(SRAM) - ALIGN(SIZEOF(.data), 4) : {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > SRAM AT > FLASH
}
