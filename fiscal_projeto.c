#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/tcp.h"
#include "hardware/adc.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "hardware/gpio.h"
#include "hardware/timer.h"
#include "hardware/pio.h"
#include "ssd1306_i2c.h"
#include "ssd1306_font.h"

#include "ws2812.pio.h"

// --- CONFIGURAÇÕES WI-FI ---
#define WIFI_SSID "Redmi Note 12"
#define WIFI_PASS "12345678"

// --- CONFIGURAÇÕES DE PINOS ---
#define I2C_PORT i2c1
#define PINO_SDA 14
#define PINO_SCL 15
#define MIC_PIN 28      
#define JOY_V_PIN 27    
#define BTN_A 5         
#define BTN_B 6         
#define LED_V 11        
#define LED_B 12        
#define LED_R 13        
#define BUZZER 21       
#define LED_MATRIX_PIN 7 
#define NUM_LEDS 25

typedef enum { MENU_PRINCIPAL, AJUSTE_TEMPO, MODO_AULA, MODO_PROVA } State;
State estado_atual = MENU_PRINCIPAL;

int opcao_menu = 0; 
int tempo_selecionado_min = 30;
volatile int segundos_restantes = 0;
volatile bool flag_btn_a = false;
volatile bool flag_btn_b = false;

uint8_t oled_buffer[ssd1306_buffer_length];
struct render_area frame_area;

// --- FUNÇÕES DE AUXÍLIO HARDWARE ---

void desligar_leds() { 
    gpio_put(LED_V, 0); 
    gpio_put(LED_R, 0); 
    gpio_put(LED_B, 0); 
}

static inline void put_pixel(uint32_t pixel_grb) {
    pio_sm_put_blocking(pio0, 0, pixel_grb << 8u);
}

static inline uint32_t urgb_u32(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)(r) << 8) | ((uint32_t)(g) << 16) | (uint32_t)(b);
}

void desligar_matriz() {
    for(int i=0; i<NUM_LEDS; i++) put_pixel(0);
}

void atualizar_matriz_voz(uint16_t volume) {
    int nivel = (volume > 1500) ? (volume - 1500) / 400 : 0;
    if (nivel > 5) nivel = 5;
    for (int i = 0; i < NUM_LEDS; i++) {
        int row = i / 5; 
        if (row < nivel) {
            if (row < 2) put_pixel(urgb_u32(0, 50, 0));       
            else if (row < 4) put_pixel(urgb_u32(50, 50, 0)); 
            else put_pixel(urgb_u32(80, 0, 0));              
        } else {
            put_pixel(0);
        }
    }
}

float ler_temperatura() {
    adc_select_input(4); 
    uint16_t raw = adc_read();
    float voltage = raw * (3.3f / (1 << 12));
    return 27.0f - (voltage - 0.706f) / 0.001721f;
}

float calcular_db(uint16_t raw_mic) {
    int amplitude = abs((int)raw_mic - 2048);
    if (amplitude < 1) amplitude = 1; 
    return 20.0f * log10f((float)amplitude) + 30.0f;
}

void tocar_buzzer(uint freq, uint ms) {
    uint slice = pwm_gpio_to_slice_num(BUZZER);
    uint32_t top = 125000000 / freq;
    pwm_set_wrap(slice, top);
    pwm_set_gpio_level(BUZZER, top / 2);
    sleep_ms(ms);
    pwm_set_gpio_level(BUZZER, 0);
}

void executar_sirene(uint32_t duracao_ms) {
    desligar_matriz();  
    gpio_put(LED_R, 1); 
    uint32_t ciclos = duracao_ms / 400;
    for (uint32_t i = 0; i < ciclos; i++) {
        for (int f = 400; f < 1000; f += 40) tocar_buzzer(f, 10);
        for (int f = 1000; f > 400; f -= 40) tocar_buzzer(f, 10);
    }
    pwm_set_gpio_level(BUZZER, 0);
    gpio_put(LED_R, 0);
}

// --- CALLBACKS ---

void gpio_callback(uint gpio, uint32_t events) {
    if (gpio == BTN_A) flag_btn_a = true;
    if (gpio == BTN_B) flag_btn_b = true;
}

bool timer_callback(struct repeating_timer *t) {
    if (segundos_restantes > 0) segundos_restantes--;
    return true;
}

// --- WEB SERVER LOGIC ---

static err_t http_server_callback(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    if (p == NULL) {
        tcp_close(tpcb);
        return ERR_OK;
    }

    adc_select_input(2); 
    uint16_t som_raw = adc_read();
    
    char body[256];
    snprintf(body, sizeof(body), 
             "{\"modo\":\"%s\",\"temp\":%.2f,\"db\":%.2f,\"timer\":%d}", 
             estado_atual == MODO_AULA ? "AULA" : (estado_atual == MODO_PROVA ? "PROVA" : "MENU"),
             ler_temperatura(), calcular_db(som_raw), segundos_restantes);

    char response[512];
    snprintf(response, sizeof(response),
             "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
             (int)strlen(body), body);

    tcp_write(tpcb, response, strlen(response), TCP_WRITE_FLAG_COPY);
    tcp_output(tpcb);
    tcp_recved(tpcb, p->tot_len);
    pbuf_free(p);
    return ERR_OK;
}

static err_t http_server_accept(void *arg, struct tcp_pcb *client_pcb, err_t err) {
    tcp_recv(client_pcb, http_server_callback);
    return ERR_OK;
}

// --- INICIALIZAÇÕES ---

void inicializar_hardware() {
    stdio_init_all();
    
    if (cyw43_arch_init()) {
        printf("Erro ao inicializar Wi-Fi\n");
    }
    cyw43_arch_enable_sta_mode();
    printf("Conectando ao Wi-Fi %s...\n", WIFI_SSID);
    if (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASS, CYW43_AUTH_WPA2_AES_PSK, 30000)) {
        printf("Falha na conexao!\n");
    } else {
        printf("Conectado! IP: %s\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
    }

    struct tcp_pcb *pcb = tcp_new();
    tcp_bind(pcb, IP_ADDR_ANY, 80);
    pcb = tcp_listen(pcb);
    tcp_accept(pcb, http_server_accept);

    i2c_init(I2C_PORT, ssd1306_i2c_clock * 1000);
    gpio_set_function(PINO_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PINO_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PINO_SDA); gpio_pull_up(PINO_SCL);
    ssd1306_init();

    frame_area.start_column = 0;
    frame_area.end_column = ssd1306_width - 1;
    frame_area.start_page = 0;
    frame_area.end_page = ssd1306_n_pages - 1;
    calculate_render_area_buffer_length(&frame_area);

    gpio_init(LED_V); gpio_set_dir(LED_V, GPIO_OUT);
    gpio_init(LED_B); gpio_set_dir(LED_B, GPIO_OUT);
    gpio_init(LED_R); gpio_set_dir(LED_R, GPIO_OUT);
    gpio_init(BTN_A); gpio_set_dir(BTN_A, GPIO_IN); gpio_pull_up(BTN_A);
    gpio_init(BTN_B); gpio_set_dir(BTN_B, GPIO_IN); gpio_pull_up(BTN_B);
    gpio_set_irq_enabled_with_callback(BTN_A, GPIO_IRQ_EDGE_FALL, true, &gpio_callback);
    gpio_set_irq_enabled(BTN_B, GPIO_IRQ_EDGE_FALL, true);

    adc_init();
    adc_gpio_init(MIC_PIN);
    adc_gpio_init(JOY_V_PIN);
    adc_set_temp_sensor_enabled(true);

    uint offset = pio_add_program(pio0, &ws2812_program);
    ws2812_program_init(pio0, 0, offset, LED_MATRIX_PIN, 800000, false);

    gpio_set_function(BUZZER, GPIO_FUNC_PWM);
    pwm_set_enabled(pwm_gpio_to_slice_num(BUZZER), true);
    
    desligar_leds();
    desligar_matriz();
}

void atualizar_display() {
    memset(oled_buffer, 0, ssd1306_buffer_length);
    switch (estado_atual) {
        case MENU_PRINCIPAL:
            ssd1306_draw_string(oled_buffer, 25, 0, "FISCAL SALA");
            ssd1306_draw_string(oled_buffer, 5, 20, opcao_menu == 0 ? "> [MODO AULA]" : "  MODO AULA");
            ssd1306_draw_string(oled_buffer, 5, 30, opcao_menu == 1 ? "> [MODO PROVA]" : "  MODO PROVA");
            ssd1306_draw_string(oled_buffer, 5, 40, opcao_menu == 2 ? "> [MODO EXEMPLO]" : "  MODO EXEMPLO");
            break;
        case AJUSTE_TEMPO:
            char t_buf[20];
            sprintf(t_buf, "TEMPO: %d min", tempo_selecionado_min);
            ssd1306_draw_string(oled_buffer, 10, 0, "AJUSTE PROVA");
            ssd1306_draw_string(oled_buffer, 10, 25, t_buf);
            ssd1306_draw_string(oled_buffer, 0, 50, "A:START  B:VOLTAR");
            break;
        case MODO_AULA:
            ssd1306_draw_string(oled_buffer, 30, 0, "MODO AULA");
            ssd1306_draw_string(oled_buffer, 10, 30, "WEB MONITOR ON");
            ssd1306_draw_string(oled_buffer, 10, 50, "B: ENCERRAR");
            break;
        case MODO_PROVA:
            char c_buf[20];
            sprintf(c_buf, "TIME: %02d:%02d", segundos_restantes/60, segundos_restantes%60);
            ssd1306_draw_string(oled_buffer, 30, 0, "MODO PROVA");
            ssd1306_draw_string(oled_buffer, 15, 30, c_buf);
            ssd1306_draw_string(oled_buffer, 10, 50, "B: CANCELAR");
            break;
    }
    render_on_display(oled_buffer, &frame_area);
}

int main() {
    inicializar_hardware();
    struct repeating_timer timer;
    add_repeating_timer_ms(-1000, timer_callback, NULL, &timer);
    
    while (true) {
        cyw43_arch_poll(); 
        atualizar_display();
        
        adc_select_input(1); 
        uint16_t joy_v = adc_read();

        if (estado_atual == MENU_PRINCIPAL) {
            // --- CORREÇÃO: Forçar matriz a apagar no menu ---
            desligar_matriz(); 
            desligar_leds();

            if (joy_v < 500) { if(opcao_menu > 0) opcao_menu--; sleep_ms(200); }
            else if (joy_v > 3500) { if(opcao_menu < 2) opcao_menu++; sleep_ms(200); }
            if (flag_btn_a) {
                flag_btn_a = false;
                if(opcao_menu == 0) estado_atual = MODO_AULA;
                else if(opcao_menu == 1) estado_atual = AJUSTE_TEMPO;
                else if(opcao_menu == 2) { 
                    segundos_restantes = 10;
                    estado_atual = MODO_PROVA;
                }
            }
        } 
        else if (estado_atual == AJUSTE_TEMPO) {
            // --- OPCIONAL: Desligar matriz aqui também ---
            desligar_matriz();

            if (joy_v < 500 && tempo_selecionado_min < 240) { tempo_selecionado_min += 30; sleep_ms(200); }
            else if (joy_v > 3500 && tempo_selecionado_min > 30) { tempo_selecionado_min -= 30; sleep_ms(200); }
            if (flag_btn_a) {
                flag_btn_a = false;
                segundos_restantes = tempo_selecionado_min * 60;
                estado_atual = MODO_PROVA;
            }
            if (flag_btn_b) { flag_btn_b = false; estado_atual = MENU_PRINCIPAL; }
        }
        else if (estado_atual == MODO_AULA || estado_atual == MODO_PROVA) {
            adc_select_input(2); 
            uint16_t som_raw = adc_read();

            if (estado_atual == MODO_PROVA && segundos_restantes <= 0) {
                desligar_matriz();      
                executar_sirene(5000);  
                estado_atual = MENU_PRINCIPAL;
            } else {
                atualizar_matriz_voz(som_raw);
            }

            if (flag_btn_b) {
                flag_btn_b = false;
                desligar_matriz();
                estado_atual = MENU_PRINCIPAL;
            }
        }
        sleep_ms(10); 
    }
}