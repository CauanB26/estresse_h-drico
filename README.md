# Monitor de Estresse Hídrico em Plantas

Sistema embarcado de monitoramento de microclima para detecção de condições de estresse hídrico em plantas, desenvolvido por **Bernardo Cicchelli**, **Cauan Magalhães** e **Felipe Siaba** para a disciplina de Sistemas Embarcados do Centro Universitário IBMEC, Rio de Janeiro.

---

## Sobre o Projeto

O sistema monitora em tempo real quatro variáveis ambientais ao redor de plantas em vasos ou jardins: temperatura ambiente, umidade relativa do ar, temperatura superficial próxima à planta e luminosidade. Os dados são exibidos em um LCD 16×2 com rotação de telas e, quando alguma variável ultrapassa os limiares configurados, um buzzer emite alertas sonoros. Toda a aquisição é também transmitida via Serial para registro.

A abordagem científica é fundamentada em três estudos:

- **González-Dugo et al. (2021)** demonstra que o estresse hídrico eleva a temperatura foliar entre 6 °C e 8 °C acima do ambiente — o diferencial entre `DHT11` e `NTC` é o principal indicador usado neste projeto.
- **Jones (2024)** justifica a necessidade de medir o microclima completo para evitar interpretações erradas da temperatura da planta.
- **Still et al. (2022)** mostra como a radiação solar e a luminosidade influenciam a resposta térmica independentemente do estresse hídrico.

> Nenhum modelo de inteligência computacional (machine learning ou similar) é utilizado nesta versão do protótipo. A detecção de condições críticas é feita por limiarização estática baseada nos valores reportados na literatura.

---

## Hardware

### Componentes

| Componente | Modelo / Especificação | Função |
| --- | --- | --- |
| Microcontrolador | Arduino Mega 2560 | Processamento central |
| Sensor de temperatura e umidade | DHT11 | Temperatura e umidade ambiente |
| Termistor | NTC 10 kΩ (β = 3950) | Temperatura superficial próxima à planta |
| Sensor de luminosidade | LDR (fotoresistor) | Intensidade luminosa |
| Display | LCD 16×2 (HD44780) | Exibição local dos dados |
| Atuador sonoro | Buzzer piezoelétrico | Alertas sonoros |
| Resistor divisor NTC | 10 kΩ | Divisor de tensão com o NTC |

### Mapeamento de Pinos

| Pino Arduino | Componente | Observação |
| --- | --- | --- |
| D2 | DHT11 — DATA | Pull-up interno do DHT |
| A0 | LDR | Divisor de tensão com resistor de pull-down |
| A1 | NTC 10 kΩ | Divisor de tensão — NTC entre A1 e GND, 10 kΩ entre VCC e A1 |
| D8 | Buzzer | Saída digital / PWM (tone) |
| D9 | Backlight LCD | PWM — brilho configurável via `LCD_BKL_VAL` |
| D12 | LCD — RS | — |
| D11 | LCD — E (Enable) | — |
| D5 | LCD — D4 | — |
| D4 | LCD — D5 | — |
| D3 | LCD — D6 | — |
| D6 | LCD — D7 | — |

---

## Software

### Ambiente de Desenvolvimento

| Item | Versão / Detalhe |
| --- | --- |
| IDE | Arduino IDE 2.x |
| Linguagem | C++ (padrão Arduino / AVR-GCC) |
| Placa alvo | Arduino Mega 2560 (ATmega2560, 16 MHz, 8 kB SRAM) |

### Bibliotecas

| Biblioteca | Versão testada | Finalidade |
| --- | --- | --- |
| `LiquidCrystal` | Built-in (Arduino IDE) | Controle do LCD HD44780 via interface 4 bits |
| `DHT sensor library` (Adafruit) | ≥ 1.4.x | Leitura do sensor DHT11 |
| `math.h` | Padrão AVR-libc | Função `log()` para equação de Steinhart-Hart |

### Estrutura do Código

```text
estresse_hídrico.ino
├── setup()              — inicialização: Serial, DHT, LCD, buzzer
├── lerTemperaturaPlanta() — converte leitura analógica do NTC para °C (equação Beta)
├── avaliarStatus()      — classifica o microclima por limiarização
├── tocarAlerta()        — aciona/desliga o buzzer
└── loop()               — ciclo principal: leitura → avaliação → exibição → alerta
```

### Limiares de Alerta

| Variável | Limite inferior | Limite superior | Status gerado |
| --- | --- | --- | --- |
| Temperatura (amb. ou planta) | < 10 °C | > 30 °C | `ALERTA:FRIO` / `ALERTA:CALOR` |
| Umidade relativa | < 50 % | > 85 % | `ALERTA:SECO` / `ALERTA:UMIDO` |
| Luminosidade (bruto A0) | — | > 950 | `ALERTA:LUZ` |

---

## Customizações

Esta seção descreve os esforços de desenvolvimento para adaptar o software além do uso direto das bibliotecas padrão.

### 1. Equação Beta para o NTC (sem biblioteca externa)

O cálculo da temperatura pelo termistor NTC segue a equação de Steinhart-Hart simplificada (equação Beta), implementada manualmente em `lerTemperaturaPlanta()`:

```text
1/T = 1/T₀ + (1/β) · ln(R/R₀)
```

Não existe biblioteca Arduino padrão para NTC; toda a conversão analógico → resistência → temperatura foi escrita do zero, incluindo proteção contra divisão por zero (`raw == 0`).

### 2. Rotação automática de telas no LCD sem `delay()` bloqueante

A alternância entre as três telas de exibição é controlada por temporização não-bloqueante usando `millis()`, mantendo o loop responsivo para leitura de sensores e acionamento do buzzer a cada 500 ms, enquanto o LCD atualiza a cada 3 s.

### 3. Sistema de alertas com limiarização multicritério

A função `avaliarStatus()` avalia quatro variáveis independentes com prioridade definida (calor > frio > umidade > luz), retornando um código de status único que é usado tanto no LCD quanto no log Serial. A lógica de prioridade foi definida com base nos riscos relativos documentados na literatura botânica consultada.

### 4. Otimização de SRAM com macro `F()`

Todas as strings literais exibidas no Serial Monitor e no LCD foram migradas para a memória Flash usando a macro `F()` do Arduino, reduzindo o consumo de SRAM estática em aproximadamente 180 bytes — relevante dado o contexto de execução contínua no ATmega2560.

### 5. Controle de brilho do LCD via PWM configurável

O backlight do LCD é controlado por sinal PWM no pino D9, com valor configurável através da constante `LCD_BKL_VAL`, permitindo ajuste de brilho sem hardware adicional.

---

## Como Usar

1. Instale as bibliotecas `DHT sensor library` (Adafruit) e `Adafruit Unified Sensor` pelo Gerenciador de Bibliotecas da Arduino IDE.
2. Monte o circuito conforme o mapeamento de pinos acima.
3. Abra `estresse_hídrico.ino` na Arduino IDE, selecione a placa **Arduino Mega 2560** e a porta COM correta.
4. Faça o upload do sketch.
5. Abra o Serial Monitor a **9600 baud** para acompanhar o log em tempo real.

---

## Próximos Passos

- **DS18B20** à prova d'água para temperatura do caule
- **Higrômetro FC-28** para umidade do solo
- **Módulo Wi-Fi ESP-01** para alertas remotos via ThingSpeak
- **MLX90614** (infravermelho) para temperatura foliar sem contato
- **Relé + bomba d'água** para irrigação automática
- Substituição da limiarização estática por modelo de classificação baseado em dados históricos coletados pelo protótipo

---

## Referências

- González-Dugo, M. P. et al. (2021). DOI: [10.3390/su13073910](https://doi.org/10.3390/su13073910)
- Jones, H. G. (2024). DOI: [10.34133/plantphenomics.0169](https://doi.org/10.34133/plantphenomics.0169)
- Still, C. et al. (2022). DOI: [10.1038/s41598-022-22582-6](https://doi.org/10.1038/s41598-022-22582-6)
- Blanco, V. et al. (2023). DOI: [10.3389/fpls.2023.1197437](https://doi.org/10.3389/fpls.2023.1197437)
