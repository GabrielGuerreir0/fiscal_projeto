cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Configurações do SDK e Board
set(PICO_BOARD pico_w CACHE STRING "Board type")
include(pico_sdk_import.cmake)

project(fiscal_projeto C CXX ASM)
pico_sdk_init()

# 1. PRIMEIRO DECLARA O EXECUTÁVEL
add_executable(fiscal_projeto 
    fiscal_projeto.c
    inc/ssd1306_i2c.c
)

# 2. DEPOIS GERA O HEADER PIO (Agora o alvo 'fiscal_projeto' já existe)
# Certifique-se de que o arquivo ws2812.pio está na raiz do projeto
pico_generate_pio_header(fiscal_projeto ${CMAKE_CURRENT_LIST_DIR}/ws2812.pio)

pico_set_program_name(fiscal_projeto "fiscal_projeto")
pico_enable_stdio_uart(fiscal_projeto 1)
pico_enable_stdio_usb(fiscal_projeto 1)

# Bibliotecas do hardware
target_link_libraries(fiscal_projeto
    pico_stdlib 
    hardware_adc 
    hardware_pwm 
    hardware_i2c 
    hardware_timer
    hardware_pio      # Essencial para a Matriz de LEDs 
    pico_cyw43_arch_none
    pico_cyw43_arch_lwip_threadsafe_background
)

# Onde procurar os arquivos .h
target_include_directories(fiscal_projeto PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/inc
)

pico_add_extra_outputs(fiscal_projeto)