; ============================================
; EXEMPLO BOM — Interrupções + Sleep Mode
; CPU em repouso quase todo o tempo!
; ============================================
; Plataforma: AVR (ATmega328)
; ============================================

.include "m328Pdef.inc"

; Constantes
.equ    TENSAO_MAX  = 200   ; ~4.2V (bateria cheia) em valor ADC

.org 0x0000
    rjmp    INICIO              ; reset

; 🔔 Vetor de Interrupção do ADC (só executa quando há leitura!)
.org ADCCaddr
    rjmp    ISR_ADC_PRONTO

; ============================================
INICIO:
; --- Configura Stack Pointer ---
    ldi     r16, HIGH(RAMEND)
    out     SPH, r16
    ldi     r16, LOW(RAMEND)
    out     SPL, r16

; --- Configura saída do relé (PB5) ---
    ldi     r16, (1<<DDB5)
    out     DDRB, r16

; --- Configura ADC ---
    ; Referência: AVcc | Canal: ADC0
    ldi     r16, (1<<REFS0)
    sts     ADMUX, r16

    ; Habilita ADC | Habilita interrupção | Prescaler 128
    ; Prescaler 128 = clock mais lento = menos consumo!
    ldi     r16, (1<<ADEN)|(1<<ADIE)|(1<<ADPS2)|(1<<ADPS1)|(1<<ADPS0)
    sts     ADCSRA, r16

; --- Configura Timer para disparar leitura a cada 1 segundo ---
    ldi     r16, (1<<WGM12)|(1<<CS12)|(1<<CS10)  ; CTC, prescaler 1024
    out     TCCR1B, r16
    ldi     r16, HIGH(15624)    ; conta até 15624 = 1 segundo
    out     OCR1AH, r16
    ldi     r16, LOW(15624)
    out     OCR1AL, r16
    ldi     r16, (1<<OCIE1A)    ; habilita interrupção do timer
    sts     TIMSK1, r16

; --- Habilita interrupções globais ---
    sei

; ============================================
; 😴 LOOP PRINCIPAL — CPU DORME AQUI!
; ============================================
LOOP_SLEEP:
    ; Configura modo IDLE (o mais leve — acorda por qualquer interrupção)
    ldi     r16, (0<<SM2)|(0<<SM1)|(0<<SM0)
    out     SMCR, r16

    ; 💤 CPU entra em sleep — consumo cai de ~15mA para ~0.1mA!
    sleep

    ; Quando a interrupção acordar a CPU, ela executa a ISR
    ; e volta pra cá — dormindo de novo!
    rjmp    LOOP_SLEEP

; ============================================
; 🔔 ISR — Executada 1x por segundo pelo Timer
;    Só dispara a conversão ADC
; ============================================
ISR_TIMER:
    ; Inicia conversão ADC (resultado virá via interrupção)
    lds     r16, ADCSRA
    ori     r16, (1<<ADSC)      ; bit ADSC = start conversion
    sts     ADCSRA, r16
    reti                        ; retorna e CPU volta a dormir!

; ============================================
; 🔔 ISR — Executada quando ADC termina a leitura
; ============================================
ISR_ADC_PRONTO:
    ; Lê resultado do ADC (10 bits: ADCL primeiro, depois ADCH!)
    lds     r16, ADCL           ; byte baixo
    lds     r17, ADCH           ; byte alto

    ; Compara com tensão máxima
    cpi     r16, LOW(TENSAO_MAX)
    ldi     r18, HIGH(TENSAO_MAX)
    cpc     r17, r18

    brsh    DESLIGA_CARREGADOR  ; se ADC >= TENSAO_MAX → bateria cheia!

LIGA_CARREGADOR:
    sbi     PORTB, PB5          ; relé ON → continua carregando
    reti

DESLIGA_CARREGADOR:
    cbi     PORTB, PB5          ; relé OFF → carregamento completo!
    reti

; ============================================
; Resultado: CPU ativa < 0.1% do tempo
; Consumo: ~0.1mA vs ~15mA do polling
; Economia: ~99% no controlador!
; ============================================