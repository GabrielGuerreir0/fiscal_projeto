# 📚 FISCAL SALA - Sistema de Monitoramento para Ambientes Educacionais

Um sistema embarcado completo desenvolvido para Raspberry Pi Pico W (RP2040) que monitora ambientes de aula e prova em tempo real, com controle de tempo, detecção de som, exibição em OLED e feedback visual/auditivo.

---

## 🎯 Características Principais

- **Dois Modos de Operação:**
  - 🎓 **Modo Aula**: Monitoramento contínuo do ambiente
  - 📝 **Modo Prova**: Cronômetro com tempo ajustável (30-240 minutos)

- **Sensores Integrados:**
  - 🎤 Microfone (ADC) para detecção de nível de som (em dB)
  - 🌡️ Sensor de temperatura interna (built-in RP2040)
  - 🕹️ Joystick analógico para navegação

- **Feedback Visual:**
  - 📱 Display OLED SSD1306 (128x64) via I2C
  - 🟩 Matriz de LEDs WS2812B (5x5, 25 LEDs endereçáveis)
  - 🔴🟢🔵 LEDs RGB simples para status

- **Feedback Auditivo:**
  - 🔊 Buzzer PWM com sirene programável
  - Notificação sonora ao fim do tempo

- **Controle:**
  - 🔘 Dois botões para navegação e confirmação
  - Joystick para ajuste de parâmetros

---

## 📋 Especificações Técnicas

### Hardware

| Componente       | Modelo                       | Função                |
| ---------------- | ---------------------------- | --------------------- |
| Microcontrolador | Raspberry Pi Pico W (RP2040) | Processamento central |
| Display          | SSD1306 128x64 OLED          | Interface do usuário  |
| Matriz LED       | WS2812B 5x5                  | Visualização de som   |
| LEDs             | RGB (vermelho, verde, azul)  | Indicadores de status |
| Buzzer           | Piezo PWM                    | Feedback auditivo     |
| Microfone        | Módulo ADC                   | Detecção de som       |
| Joystick         | Analógico                    | Navegação             |
| Botões           | Momentâneos                  | Controle              |

### Pinagem

```
I2C Interface:
  - SDA (PINO_SDA):     GPIO 14
  - SCL (PINO_SCL):     GPIO 15

ADC Inputs:
  - Microfone (MIC_PIN):     GPIO 28 (ADC2)
  - Joystick V (JOY_V_PIN):  GPIO 27 (ADC1)

Digital I/O:
  - Botão A (BTN_A):    GPIO 5
  - Botão B (BTN_B):    GPIO 6
  - LED Verde (LED_V):  GPIO 11
  - LED Azul (LED_B):   GPIO 12
  - LED Vermelho (LED_R):GPIO 13
  - Buzzer (BUZZER):    GPIO 21 (PWM)
  - Matriz LED (LED_MATRIX_PIN): GPIO 7 (PIO)

Sensor Interno:
  - Temperatura:        ADC4 (sensor RP2040)
```

---

## 🚀 Início Rápido

### Pré-requisitos

- **Raspberry Pi Pico W** com RP2040
- **Pico SDK** instalado
- **CMake** e **arm-none-eabi-gcc**
- **Python 3.7+** (para ferramentas)

### Instalação do Ambiente

#### No Ubuntu/Debian:

```bash
# Instalar dependências
sudo apt update
sudo apt install cmake gcc-arm-none-eabi build-essential

# Clonar Pico SDK
git clone https://github.com/raspberrypi/pico-sdk.git
export PICO_SDK_PATH=~/pico-sdk

# Clonar seu projeto
git clone <seu-repositorio>
cd fiscal-sala
```

#### No Windows (com WSL ou MinGW):

```bash
# Seguir guia oficial: https://datasheets.raspberrypi.com/pico/getting-started-with-pico.pdf
```

### Compilação

```bash
# Criar diretório de build
mkdir build
cd build

# Configurar CMake
cmake ..

# Compilar
make
```

O arquivo `.uf2` será gerado em `build/fiscal_sala.uf2`

### Upload para Pico

1. **Conectar o Pico em modo BOOTSEL:**
   - Pressione o botão BOOTSEL enquanto conecta via USB
   - O Pico aparecerá como unidade de armazenamento

2. **Copiar o arquivo:**

   ```bash
   cp fiscal_sala.uf2 /media/<seu-usuario>/RPI-RP2040/
   ```

3. **Pronto!** O Pico reiniciará automaticamente

---

## 📱 Interface e Estados

### Menu Principal

```
        FISCAL SALA
  > [MODO AULA]
    MODO PROVA
    EXEMPLO
```

**Controles:**

- 🕹️ Joystick ↑/↓: Navegar opções
- 🔘 Botão A: Selecionar
- 🔘 Botão B: Voltar

### Modo Aula

- Monitoramento contínuo de temperatura e som
- Matriz LED exibe nível de som em tempo real
- Dados enviados via serial a cada 1 segundo

**LEDs da Matriz:**

- 🟢 Filas 0-1: Som baixo (0-50 dB)
- 🟡 Filas 2-3: Som médio (50-100 dB)
- 🔴 Fila 4: Som alto (>100 dB)

### Modo Prova

- **Ajuste de Tempo:** Selecione duração (30-240 minutos)
- **Cronômetro:** Contagem regressiva em tempo real
- **Alerta:** Sirene e LED vermelho ao fim do tempo

---

## 💻 Estrutura do Código

```c
main()
├── inicializar_hardware()      // Setup de GPIO, I2C, ADC, PWM
├── add_repeating_timer_ms()    // Timer de 1s para countdown
├── Main Loop (while true)
│   ├── atualizar_display()     // Renderizar OLED
│   ├── Leitura de Sensores
│   │   ├── ADC Joystick
│   │   ├── ADC Microfone
│   │   └── Sensor Temperatura
│   ├── State Machine
│   │   ├── MENU_PRINCIPAL
│   │   ├── AJUSTE_TEMPO
│   │   ├── MODO_AULA
│   │   └── MODO_PROVA
│   └── Atualizar Outputs
│       ├── LEDs RGB
│       ├── Matriz WS2812B
│       └── Buzzer PWM
```

### Principais Funções

| Função                   | Descrição                              |
| ------------------------ | -------------------------------------- |
| `inicializar_hardware()` | Configura GPIO, I2C, ADC, PWM e PIO    |
| `atualizar_display()`    | Renderiza conteúdo no OLED via state   |
| `atualizar_matriz_voz()` | Atualiza matriz LED baseado em som     |
| `ler_temperatura()`      | Lê sensor interno (conversão mV→°C)    |
| `calcular_db()`          | Converte amplitude ADC para dB         |
| `tocar_buzzer()`         | Gera tom PWM com frequência específica |
| `executar_sirene()`      | Toca sirene com frequência variável    |
| `gpio_callback()`        | Handler de interrupção dos botões      |
| `timer_callback()`       | Decrementa contador de segundos        |

---

## 🔧 Configuração e Customização

### Alterar Pinos

Edite as constantes no início do arquivo:

```c
#define I2C_PORT i2c1
#define PINO_SDA 14
#define PINO_SCL 15
#define MIC_PIN 28
// ... resto dos pinos
```

### Ajustar Sensibilidade do Microfone

```c
// Na função atualizar_matriz_voz()
int nivel = (volume > 1500) ? (volume - 1500) / 400 : 0;
// Aumentar 1500 = menos sensível
// Aumentar 400 = mais gradual
```

### Personalizar Cores da Matriz

```c
// Na função atualizar_matriz_voz()
if (row < 2) put_pixel(urgb_u32(0, 50, 0));       // Verde (customizar aqui)
else if (row < 4) put_pixel(urgb_u32(50, 50, 0)); // Amarelo
else put_pixel(urgb_u32(80, 0, 0));               // Vermelho
```

### Tempos de Prova

```c
// Faixa padrão: 30-240 minutos
tempo_selecionado_min += 30; // Incremento de 30 em 30 minutos
```

---

## 🔍 Monitoramento Serial

O sistema envia dados pela serial a cada segundo (115200 baud):

```
MODO: AULA | Temp: 27.35 C | Som: 45.23 dB
MODO: AULA | Temp: 27.34 C | Som: 52.18 dB
MODO: PROVA | Temp: 27.36 C | Som: 38.45 dB
```

**Ler dados (Linux/Mac):**

```bash
minicom -D /dev/ttyACM0 -b 115200
# ou
screen /dev/ttyACM0 115200
```

**Ler dados (Windows):**

- Use PuTTY ou Arduino IDE Serial Monitor
- Velocidade: 115200 baud

---

## 🐛 Troubleshooting

### Display OLED não aparece

- ✅ Verificar conexão I2C (SDA/SCL)
- ✅ Confirmar endereço I2C: `0x3C` (padrão SSD1306)
- ✅ Testar com scanner I2C:
  ```c
  // Adicionar código de debug em inicializar_hardware()
  printf("I2C OK\n");
  ```

### Matriz LED não responde

- ✅ Verificar pino de dados (GPIO 7)
- ✅ Confirmar frequência PIO (800 kHz para WS2812B)
- ✅ Testar com `desligar_matriz()` + `put_pixel()`

### Botões não funcionam

- ✅ Verificar GPIO_IN e pull-up
- ✅ Confirmar callbacks habilitados
- ✅ Testar com LED para debug

### Microfone com ruído

- ✅ Aumentar threshold em `ler_temperatura()`
- ✅ Adicionar filtro capacitivo
- ✅ Verificar alimentação do módulo ADC

---

## 📊 Pinagem Visual

```
         ┌─────────────────┐
    GP0  │█ U █ USB █ U █│ VBUS
    GP1  │█   RP2040  █│ GND
   GND   │█           █│
    GP2  │█   PICO W  █│ GP27 (JOY_V)
    GP3  │█           █│ GP26
    GP4  │█ BOOTSEL   █│ GP25
    GP5  │█ BTN_A     █│ GP24
    GP6  │█ BTN_B     █│ GP23
    GP7  │█ LED_MAT   █│ GP22
    GP8  │█           █│ GP21 (BUZZER)
    GP9  │█ GND   GND █│ GP20
   GP10  │█ GP11  GP12█│ GP19
   GP11  │█ LED_V GP13█│ GP18
   GP12  │█ LED_B LED_R│ GP17
   GP13  │█ TP TP GND █│ GND
   GND   │█ GND  MOSI █│
   GP14  │█ SDA       █│ GP16
   GP15  │█ SCL  GP28 █│ MIC_PIN
         └─────────────────┘
```

---

## 📚 Dependências Externas

O código utiliza:

- **Pico SDK** (oficial)
- **Biblioteca SSD1306** (fornecida: `ssd1306_i2c.h`, `ssd1306_font.h`)
- **Programa PIO WS2812B** (fornecido: `ws2812.pio.h`)

Certifique-se de ter estes arquivos no diretório `include/`

---

## 🎨 Estrutura de Arquivos Esperada

```
fiscal-sala/
├── CMakeLists.txt
├── src/
│   └── main.c              (arquivo principal)
├── include/
│   ├── ssd1306_i2c.h
│   ├── ssd1306_font.h
│   └── ws2812.pio.h
├── README.md
└── .gitignore
```

---

## 📖 Documentação Adicional

- [Datasheet RP2040](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf)
- [Guia Pico W](https://datasheets.raspberrypi.com/pico/pico-w-datasheet.pdf)
- [Pico C/C++ SDK](https://datasheets.raspberrypi.com/pico/raspberry-pi-pico-c-sdk.pdf)
- [WS2812B Datasheet](https://datasheets.worldsemi.com/ws2812b_en.pdf)
- [SSD1306 Datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)

---

## 🤝 Contribuindo

Sugestões de melhorias:

- [ ] Salvar configurações em EEPROM
- [ ] Adicionar detecção de presença (PIR sensor)
- [ ] Implementar WiFi para sincronização (Pico W)
- [ ] Modo dark/light para OLED
- [ ] Histórico de dados (SD card)
- [ ] Calibração de sensores via interface

---

## 📄 Licença

Este projeto é fornecido como está. Sinta-se livre para modificar e distribuir conforme necessário.

---

## 💡 Dicas de Desenvolvimento

### Debug Serial

Adicione prints estratégicos:

```c
printf("DEBUG: estado=%d, tempo=%d\n", estado_atual, segundos_restantes);
```

### Aumentar Velocidade de Desenvolvimento

Use simulador de Raspberry Pi Pico W ou plataforma online:

- [Wokwi.com](https://wokwi.com) - Simulador online com Pico W

### Otimizar Consumo de Energia

```c
// Reduzir frequência de atualização
sleep_ms(100);  // ao invés de 50ms

// Desligar componentes não utilizados
adc_set_temp_sensor_enabled(false);
```

---

**Desenvolvido com ❤️ para educadores e makers**

_Última atualização: 2026_
