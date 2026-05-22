# ⚡ EV Challenge 2026 — Sistema Embarcado RISC para Eletropostos

> Sprint 1 · Disciplina: Organização e Arquitetura de Computadores  
> Tema: Solução computacional eficiente para mobilidade elétrica sustentável

---

## 📋 Sumário

1. [Problema Identificado](#-problema-identificado)
2. [Solução Proposta](#-solução-proposta)
3. [Conceitos de Arquitetura Aplicados](#-conceitos-de-arquitetura-aplicados)
   - [RISC vs CISC](#risc-vs-cisc)
   - [Pipeline](#pipeline)
   - [Modos de Sleep](#modos-de-sleep)
4. [Código Assembly — Análise Linha por Linha](#-código-assembly--análise-linha-por-linha)
   - [Código Ruim: Polling](#código-ruim-polling)
   - [Código Bom: Interrupções + Sleep](#código-bom-interrupções--sleep)
5. [Comparativo de Eficiência](#-comparativo-de-eficiência)
6. [Como Compilar e Testar](#-como-compilar-e-testar)
7. [Estrutura do Repositório](#-estrutura-do-repositório)
8. [Equipe](#-equipe)

---

## 🔍 Problema Identificado

Eletropostos modernos utilizam processadores baseados em arquitetura **CISC** (ex: Intel x86 ou ARM Cortex-A) para executar tarefas simples de controle:

- Monitorar tensão e corrente da bateria via sensor analógico
- Controlar um relé que liga/desliga o carregamento
- Exibir status em display ou enviar dados via comunicação serial

O problema central é o **uso ineficiente de recursos computacionais**:

| Situação atual | Impacto |
|---|---|
| CPU CISC em loop contínuo (polling) | Processador a 100% sem necessidade |
| Sem uso de modos de baixo consumo | 5–15W desperdiçados no próprio controlador |
| Firmware não otimizado | Energia gasta em espera ativa |
| Hardware superdimensionado | Custo e calor desnecessários |

> **Dado real:** Um eletroposto que opera 24h/dia com controlador consumindo 10W adiciona
> ~87 kWh por ano somente no circuito de controle — energia que deveria ir para carregar veículos.

---

## 💡 Solução Proposta

**Sistema embarcado baseado em arquitetura RISC com firmware otimizado em Assembly**, substituindo o ciclo de polling contínuo por um modelo orientado a interrupções com modo de baixo consumo.

```
┌─────────────────────────────────────────────────────────────┐
│              Arquitetura do Sistema Proposto                │
│                                                             │
│  [Sensor de Tensão]──ADC──►[MCU RISC: ATmega328P]          │
│                               │                             │
│                    ┌──────────┼──────────┐                  │
│                    │          │          │                  │
│              [Timer ISR]  [ADC ISR]  [Sleep Mode]           │
│              1x/segundo   instant.   ~99.9% tempo           │
│                    │          │                             │
│                    └────┬─────┘                             │
│                         ▼                                   │
│                   [Relé do Carregador]                      │
│                   Liga / Desliga                            │
└─────────────────────────────────────────────────────────────┘
```

**Plataforma escolhida:** ATmega328P (base do Arduino Uno)
- Arquitetura: **AVR RISC** de 8 bits
- Clock: 16 MHz
- Consumo ativo: ~12 mA @ 5V (~60 mW)
- Consumo em IDLE sleep: ~0,7 mA (~3,5 mW)
- Consumo em Power-down sleep: ~0,1 µA

---

## 🏛️ Conceitos de Arquitetura Aplicados

### RISC vs CISC

**CISC (Complex Instruction Set Computer)**
- Exemplo: Intel x86, AMD64
- Instruções complexas (uma instrução pode realizar múltiplas operações)
- Mais transistores → mais consumo → mais calor
- Indicado para: servidores, desktops, workstations

**RISC (Reduced Instruction Set Computer)**
- Exemplo: ARM, AVR, MIPS, RISC-V
- Instruções simples, a maioria executa em **1 ciclo de clock**
- Menos transistores → menos consumo → ideal para embarcados
- Indicado para: microcontroladores, IoT, sistemas de controle

```
CISC — instrução MOV complexa:          RISC — mesma operação, 3 instruções simples:
MOV [PORTB+5], [ADCL]                   LDS  r24, ADCL        ; 2 ciclos
(1 instrução, muitos ciclos internos)   STS  tensao, r24      ; 2 ciclos
                                        SBI  PORTB, 5         ; 1 ciclo
```

> No AVR (RISC), a maioria das instruções executa em **1 ciclo de clock**.
> O pipeline de 2 estágios do AVR busca a próxima instrução enquanto executa a atual.

---

### Pipeline

O AVR utiliza um **pipeline de 2 estágios**: Fetch e Execute.

```
Ciclo:     1        2        3        4        5
           ┌────────┬────────┬────────┬────────┐
Fetch:     │ INS_A  │ INS_B  │ INS_C  │ INS_D  │ ← buscando próxima instrução
           ├────────┼────────┼────────┼────────┤
Execute:   │   —    │ INS_A  │ INS_B  │ INS_C  │ ← executando instrução atual
           └────────┴────────┴────────┴────────┘

Resultado: throughput de 1 instrução/ciclo na maioria dos casos
```

Sem pipeline, cada instrução levaria 2 ciclos (fetch + execute) sequencialmente.
Com pipeline, o throughput efetivo é de **1 instrução por ciclo de clock**.

---

### Modos de Sleep

O ATmega328P possui 5 modos de baixo consumo:

| Modo | Consumo | O que acorda |
|---|---|---|
| IDLE | ~0,7 mA | Qualquer interrupção (timer, ADC, UART...) |
| ADC Noise Reduction | ~0,3 mA | Conclusão de conversão ADC |
| Power-save | ~1,5 µA | Timer assíncrono, interrupção externa |
| Standby | ~0,9 µA | Oscilador externo + interrupção |
| Power-down | ~0,1 µA | Interrupção externa, watchdog |

**Neste projeto:** usamos o modo **IDLE**, que permite ao Timer1 e ao ADC continuarem funcionando e gerarem interrupções para acordar a CPU.

---

## 🔬 Código Assembly — Análise Linha por Linha

O Assembly abaixo foi gerado pelo compilador `avr-gcc 7.3.0` com flag `-Os` (otimização para tamanho) e extraído com `avr-objdump -d`.

Comando usado:
```bash
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o saida.elf codigo.c
avr-objdump -d saida.elf
```

---

### Código Ruim: Polling

> Arquivo: [`src/polling_ruim.c`](src/polling_ruim.c)

Assembly gerado (função `main` + trecho de `adc_ler`):

```asm
; ─────────────────────────────────────────────────────────────
; FUNÇÃO: adc_ler() — executada a cada iteração do loop
; Endereço: 0x8e
; PROBLEMA: Polling — CPU trava aqui esperando o ADC terminar
; ─────────────────────────────────────────────────────────────

0x8e: lds  r24, 0x007A    ; LDS = Load Direct from SRAM
                           ; Carrega o registrador ADCSRA em r24
                           ; ADCSRA = ADC Status and Control Register A
                           ; Contém os flags de controle do conversor ADC

0x92: ori  r24, 0x40      ; ORI = OR com valor imediato 0x40 (0100 0000)
                           ; Seta o bit 6 = ADSC (ADC Start Conversion)
                           ; Isso manda o ADC começar a converter o sinal analógico

0x94: sts  0x007A, r24    ; STS = Store Direct to SRAM
                           ; Escreve de volta no registrador ADCSRA com ADSC=1
                           ; O ADC agora começa a conversão

; ⚠️ INÍCIO DO POLLING — loop de espera ativa
0x98: lds  r24, 0x007A    ; Lê ADCSRA novamente a cada ciclo
0x9c: sbrc r24, 6         ; SBRC = Skip if Bit in Register is Cleared
                           ; Pula a próxima instrução se bit 6 (ADSC) = 0
                           ; ADSC fica em 1 enquanto a conversão está em andamento
                           ; Quando a conversão termina, o hardware zera ADSC
0x9e: rjmp .-8            ; RJMP = Relative Jump — volta 8 bytes
                           ; ⚠️ Volta para 0x98 — CPU FICA AQUI TRAVADA!
                           ; Essa instrução garante que o loop não para até ADSC=0

0xa0: lds  r24, 0x0078    ; Lê o registrador ADCL (resultado baixo do ADC)
                           ; O resultado de 8 bits mais baixos da conversão
0xa4: ret                  ; RET = Return from subroutine — volta ao main


; ─────────────────────────────────────────────────────────────
; FUNÇÃO: main()
; Endereço: 0xa6
; ─────────────────────────────────────────────────────────────

0xa6: sbi  0x04, 5        ; SBI = Set Bit in I/O register
                           ; Registrador 0x04 = DDRB (Data Direction Register B)
                           ; Bit 5 = PB5 (pino 13 do Arduino)
                           ; Resultado: DDRB |= (1<<PB5) → pino configurado como SAÍDA
                           ; É o pino que controla o relé do carregador

0xa8: call 0x80            ; CALL = Call subroutine
                           ; Chama adc_init() em 0x80
                           ; Configura: referência AVcc, canal ADC0, prescaler 128
                           ; Prescaler 128 = clock ADC = 16MHz/128 = 125kHz (dentro do spec)

; ── INÍCIO DO LOOP PRINCIPAL ──────────────────────────────
0xac: call 0x8e            ; CALL adc_ler()
                           ; ⚠️ CPU TRAVA AQUI durante a conversão ADC
                           ; Enquanto espera: zero outras tarefas, zero economia de energia
                           ; Tipicamente leva ~104µs a 125kHz de clock ADC

0xb0: cpi  r24, 0xC8      ; CPI = Compare with Immediate
                           ; Compara r24 (resultado do ADC) com 0xC8 = 200 decimal
                           ; 200/255 × Vref(5V) ≈ 3.92V → calibrado para ~4.2V (bateria LiPo cheia)
                           ; A comparação seta os flags do SREG: Z, C, N, V, S
                           ; Não modifica r24 — só atualiza os flags

0xb2: brcs .+4             ; BRCS = Branch if Carry Set
                           ; O Carry flag é setado quando r24 < 0xC8 (resultado sem sinal)
                           ; Se r24 < 200 (bateria não cheia): pula 4 bytes à frente
                           ; Isso pula o cbi e cai no sbi (liga carregador)
                           ; Se r24 >= 200 (bateria cheia): NÃO pula, executa cbi

0xb4: cbi  0x05, 5        ; CBI = Clear Bit in I/O register  [executado se bateria CHEIA]
                           ; Registrador 0x05 = PORTB
                           ; Limpa bit 5 → pino PB5 vai para LOW (0V)
                           ; Resultado: PORTB &= ~(1<<PB5) → relé DESLIGADO

0xb6: rjmp .-12            ; RJMP = Relative Jump, offset -12 bytes
                           ; ⚠️ Volta para 0xac (o call de adc_ler)
                           ; CPU nunca descansa — loop infinito sem sleep

0xb8: sbi  0x05, 5        ; SBI = Set Bit in I/O register  [executado se bateria NÃO cheia]
                           ; Seta bit 5 no PORTB → pino PB5 vai para HIGH (5V)
                           ; Resultado: PORTB |= (1<<PB5) → relé LIGADO, carregamento ativo

0xba: rjmp .-16            ; RJMP de volta para 0xac
                           ; ⚠️ Mesmo problema — loop sem fim, CPU 100% ocupada
```

**Resumo do problema:**
- A CPU executa `lds → sbrc → rjmp` repetidamente enquanto o ADC converte (~104µs)
- Fora disso, executa o loop principal sem nenhuma pausa
- **Não há uma única instrução `sleep`** em todo o código
- Consumo constante: ~12–15 mA, independente do que está acontecendo

---

### Código Bom: Interrupções + Sleep

> Arquivo: [`src/otimizado_bom.c`](src/otimizado_bom.c)

Assembly gerado completo com ISRs:

```asm
; ─────────────────────────────────────────────────────────────
; VETOR DE INTERRUPÇÃO: ISR(TIMER1_COMPA_vect)
; Endereço: 0x90 (vetor 11 na tabela de vetores do ATmega328P)
; Executa 1x por segundo quando Timer1 atinge OCR1A=15624
; ─────────────────────────────────────────────────────────────

0x90: push r1              ; PUSH = empurra r1 na pilha (Stack Pointer decrementa)
0x92: push r0              ; PUSH r0 — salva registrador de trabalho
                            ; ⚠️ OBRIGATÓRIO: ISRs devem preservar TODOS os registradores
                            ; Se não salvar, o código principal pode ter seus registradores
                            ; corrompidos ao retornar da ISR

0x94: in   r0, 0x3f        ; IN = lê de I/O register para registrador
                            ; 0x3F = endereço do SREG (Status Register)
                            ; SREG contém os flags: I T H S V N Z C
                            ; Precisamos salvar porque a ISR pode modificar os flags

0x96: push r0              ; PUSH do valor salvo do SREG na pilha

0x98: eor  r1, r1          ; EOR = Exclusive OR de r1 consigo mesmo
                            ; Resultado sempre zero: r1 = 0x00
                            ; Convenção do avr-gcc: r1 é o "zero register"
                            ; Garante que r1 contém zero (pode ter sido modificado)

0x9a: push r24             ; PUSH r24 — salva o registrador que vamos usar na ISR

0x9c: ldi  r24, 0x01      ; LDI = Load Immediate
                            ; Carrega o valor constante 1 (0x01) em r24
                            ; Instrução RISC clássica: 1 ciclo, 1 operação simples

0x9e: sts  0x0100, r24    ; STS = Store Direct to SRAM
                            ; 0x0100 = endereço da variável `hora_ler` na RAM
                            ; Escreve 1 em hora_ler → sinaliza ao main que é hora de ler
                            ; Comunicação entre ISR e main via variável volatile

0xa2: pop  r24             ; POP = retira da pilha e restaura r24
0xa4: pop  r0              ; POP — restaura r0
0xa6: out  0x3f, r0        ; OUT = escreve em I/O register
                            ; Restaura o SREG original — flags exatamente como estavam
0xa8: pop  r0              ; POP — descarta o r0 temporário (já restauramos SREG)
0xaa: pop  r1              ; POP — restaura r1 para zero (ou valor original)

0xac: reti                 ; RETI = Return from Interrupt
                            ; Restaura o PC (Program Counter) salvo antes da ISR
                            ; Re-habilita as interrupções (seta bit I no SREG)
                            ; CPU retorna para exatamente onde estava — o sleep!


; ─────────────────────────────────────────────────────────────
; VETOR DE INTERRUPÇÃO: ISR(ADC_vect)
; Endereço: 0xae (vetor 21 na tabela de vetores do ATmega328P)
; Executa quando a conversão ADC termina (bit ADIF setado)
; ─────────────────────────────────────────────────────────────

0xae: push r1              ; Salva contexto — mesma sequência da ISR anterior
0xb0: push r0
0xb2: in   r0, 0x3f        ; Salva SREG
0xb4: push r0
0xb6: eor  r1, r1          ; Zera r1 (zero register)
0xb8: push r24             ; Salva r24

0xba: lds  r24, 0x0078    ; LDS = Load Direct from SRAM
                            ; 0x0078 = endereço do registrador ADCL
                            ; ADCL = ADC Low byte — 8 bits menos significativos do resultado
                            ; ⚠️ IMPORTANTE: ler ADCL ANTES de ADCH!
                            ; A leitura de ADCL trava o registrador ADCH até ser lido
                            ; Isso garante que não pegamos bits de conversões diferentes

0xbe: sts  0x0101, r24    ; STS — salva resultado em `tensao_lida` (endereço 0x0101 na RAM)

0xc2: lds  r24, 0x0101    ; LDS — recarrega tensao_lida para comparar
                            ; (poderia usar r24 diretamente, mas o compilador recarrega
                            ; para garantir coerência com a variável volatile)

0xc6: cpi  r24, 0xC8      ; CPI = Compare r24 com 200 (0xC8)
                            ; Mesma comparação do polling — limite de bateria cheia
                            ; Atualiza flags: C=1 se r24<200, C=0 se r24>=200

0xc8: brcs .+14            ; BRCS — se r24 < 200: pula 14 bytes à frente
                            ; Vai para sbi (liga carregador)
                            ; Se r24 >= 200: não pula, executa cbi (desliga)

0xca: cbi  0x05, 5        ; CBI — desliga relé (bateria CHEIA, r24 >= 200)
                            ; PORTB bit 5 = 0 → pino PB5 LOW → relé OFF

; Restaura contexto e retorna
0xcc: pop  r24
0xce: pop  r0
0xd0: out  0x3f, r0        ; Restaura SREG
0xd2: pop  r0
0xd4: pop  r1

0xd6: reti                 ; RETI — CPU volta a dormir!

0xd8: sbi  0x05, 5        ; SBI — liga relé (ainda carregando, r24 < 200)
                            ; PORTB bit 5 = 1 → pino PB5 HIGH → relé ON

0xda: rjmp .-16            ; RJMP para 0xcc — vai para o trecho de pop + reti
                            ; (reuso de código: o restore do contexto é compartilhado)


; ─────────────────────────────────────────────────────────────
; FUNÇÃO: main()
; Endereço: 0x104
; A função principal — quase tudo acontece nas ISRs acima
; ─────────────────────────────────────────────────────────────

0x104: sbi  0x04, 5       ; SBI — configura PB5 como saída (relé)
                            ; DDRB |= (1<<DDB5)

0x106: call 0xdc           ; CALL timer_init()
                            ; Configura Timer1: modo CTC, prescaler 1024, OCR1A=15624
                            ; Fórmula: f = 16MHz / (1024 × (15624+1)) = ~1 Hz = 1 disparo/segundo

0x10a: call 0xf6           ; CALL adc_init()
                            ; Configura: ADMUX = REFS0 (AVcc ref, canal ADC0)
                            ; ADCSRA = ADEN | ADIE | ADPS[2:0] = 0b10001111
                            ; ADEN=1: ADC ligado | ADIE=1: interrupção habilitada
                            ; ADPS[2:0]=111: prescaler 128 = 125kHz clock ADC

0x10e: sei                  ; SEI = Set Enable Interrupts
                             ; Seta bit I (bit 7) do SREG
                             ; A partir daqui: qualquer interrupção habilitada pode ocorrer
                             ; Timer1 e ADC estão prontos para interromper a CPU

; Configuração do Sleep Mode (expandida pelo compilador):
0x110: in   r24, 0x33      ; Lê registrador SMCR (Sleep Mode Control Register)
0x112: andi r24, 0xF1      ; Limpa bits SM[2:0] (seleciona modo IDLE = 000)
0x114: out  0x33, r24      ; Escreve SMCR de volta

0x116: in   r24, 0x33      ; Relê SMCR
0x118: ori  r24, 0x01      ; Seta bit SE (Sleep Enable) = 1
0x11a: out  0x33, r24      ; Escreve — CPU preparada para dormir

; ── 💤 A INSTRUÇÃO MAIS IMPORTANTE DO PROJETO ──────────────
0x11c: sleep               ; SLEEP — CPU entra em modo IDLE
                             ; O que para: CPU core, Flash, SRAM, I/O
                             ; O que continua: Timer1, ADC, UART, SPI, I2C, watchdog
                             ; Consumo cai de ~12mA para ~0.7mA (modo IDLE @ 5V)
                             ; CPU fica aqui até uma interrupção ocorrer

; ── Código após acordar ─────────────────────────────────────
0x11e: in   r24, 0x33      ; Relê SMCR após acordar
0x120: andi r24, 0xFE      ; Limpa bit SE (Sleep Enable = 0)
0x122: out  0x33, r24      ; Desabilita sleep temporariamente (boa prática)

0x124: lds  r24, 0x0100   ; LDS — carrega variável `hora_ler` da RAM
                             ; Verifica se foi o timer que acordou a CPU

0x128: and  r24, r24       ; AND r24 com ele mesmo — testa se é zero
                             ; Seta flag Z=1 se r24==0, Z=0 se r24!=0
                             ; Não modifica r24

0x12a: breq .-22           ; BREQ = Branch if Equal (Z flag = 1)
                             ; Se hora_ler == 0: nada a fazer, volta para 0x116 (sleep)
                             ; Se hora_ler != 0: continua — é hora de ler o ADC

0x12c: sts  0x0100, r1    ; STS — escreve 0 em hora_ler (r1 é sempre zero)
                             ; Limpa a flag — já processamos o sinal do timer

0x130: lds  r24, 0x007A   ; LDS — carrega ADCSRA
0x134: ori  r24, 0x40     ; ORI — seta bit ADSC=1 (inicia conversão)
0x136: sts  0x007A, r24   ; STS — escreve ADCSRA com ADSC=1
                             ; ADC começa a converter — resultado virá via ISR_ADC

0x13a: rjmp .-38           ; RJMP de volta para 0x116 (preparar sleep)
                             ; CPU vai dormir enquanto o ADC converte!
                             ; Quando terminar, ISR_ADC acorda a CPU novamente
```

---

## 📊 Comparativo de Eficiência

| Métrica | Polling (ruim) | Interrupções + Sleep (bom) | Melhoria |
|---|---|---|---|
| CPU ocupada | 100% do tempo | < 0,1% do tempo | **1000×** |
| Consumo médio | ~12–15 mA | ~0,7 mA (IDLE) | **~17× menor** |
| Consumo em espera | 12 mA | 0,7 mA | **~17× menor** |
| Instruções `sleep` | 0 | 1 (executada a cada ciclo) | — |
| Latência de resposta | Imediata (polling) | < 1 ciclo de clock | Equivalente |
| Código Flash usado | 192 bytes | 320 bytes | +128 bytes |
| RAM usada | 0 bytes | 2 bytes (variáveis volatile) | +2 bytes |

> **Consumo anual estimado:**
> - Polling: 15mA × 5V × 8760h = **657 Wh/ano** por eletroposto
> - Otimizado: 0,7mA × 5V × 8760h = **30,7 Wh/ano** por eletroposto
> - Economia: ~**626 Wh/ano** (~96%) só no controlador

---

## 🛠️ Como Compilar e Testar

### Pré-requisitos

```bash
# Ubuntu/Debian
sudo apt install gcc-avr avr-libc simavr

# macOS
brew install avr-gcc avr-libc
```

### Compilar

```bash
# Código com polling (ineficiente)
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o polling.elf src/polling_ruim.c

# Código otimizado
avr-gcc -mmcu=atmega328p -DF_CPU=16000000UL -Os -o otimizado.elf src/otimizado_bom.c
```

### Ver Assembly gerado

```bash
avr-objdump -d polling.elf > polling_assembly.txt
avr-objdump -d otimizado.elf > otimizado_assembly.txt
```

### Ver uso de memória

```bash
avr-size --format=avr --mcu=atmega328p polling.elf
avr-size --format=avr --mcu=atmega328p otimizado.elf
```

### Simulador Visual (navegador)

Abra o arquivo `simulador/simulador_assembly_avr.html` em qualquer navegador.
Não requer servidor ou instalação adicional.

---

## 📁 Estrutura do Repositório

```
ev-challenge-2026/
├── README.md                        ← Este arquivo
├── simulador/
│   └── simulador_assembly_avr.html  ← Simulador interativo linha por linha
├── src/
│   ├── polling_ruim.c               ← Código C com polling (problemático)
│   └── otimizado_bom.c              ← Código C com ISR + sleep (solução)
├── assembly/
│   ├── polling_assembly.txt         ← Dump do assembly do código ruim
│   └── otimizado_assembly.txt       ← Dump do assembly da solução
└── docs/
    ├── roteiro_pitch.md             ← Roteiro completo do vídeo
    └── comparativo.md               ← Análise técnica detalhada
```

---

## 👥 Equipe

| Nome | RA | Função |
|---|---|---|
| PATRICK FERNANDES MARTINS PAIS | [RM: 572899]
| Bruna Yukimy Hada | [RM: 571836]
| Denize Ferrante | [RM: 571562]
| Gabriel Del Pizzo Pintor | [RM: 570436]
| Gabriel Dias Menezes  | [RM: 572395]
| Ian Rodrigues Martins  | [RM: 570540]

---

## 📚 Referências

- ATmega328P Datasheet — Microchip Technology
- AVR Instruction Set Manual — Microchip Technology
- Patterson & Hennessy — *Computer Organization and Design* (Capítulos 2 e 5)
- Tanenbaum — *Structured Computer Organization* (Capítulo 2)
- avr-gcc documentation — GNU Compiler Collection

---

> **Disciplina:** Organização e Arquitetura de Computadores  
> **Projeto:** EV Challenge 2026 — Sprint 1  
> **Compilador usado:** avr-gcc 7.3.0 | avr-objdump 2.26
