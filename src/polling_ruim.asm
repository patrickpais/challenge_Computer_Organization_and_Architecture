; ============================================
; EXEMPLO RUIM — Polling contínuo
; Processador trabalhando 100% o tempo todo
; mesmo sem nada para fazer!
; ============================================
; Plataforma: AVR (ATmega328 — base do Arduino)
; ============================================

.include "m328Pdef.inc"

.org 0x0000
    rjmp    INICIO          ; vetor de reset

INICIO:
    ; Configura Stack Pointer
    ldi     r16, HIGH(RAMEND)
    out     SPH, r16
    ldi     r16, LOW(RAMEND)
    out     SPL, r16

    ; Configura PB5 (LED) como saída
    ldi     r16, (1<<DDB5)
    out     DDRB, r16

; ⚠️ LOOP INFINITO — CPU nunca descansa!
LOOP_POLLING:
    in      r16, PINC       ; lê o pino do sensor A CADA CICLO
    andi    r16, 0x01       ; verifica bit 0 (sensor de tensão)
    breq    BATERIA_OK      ; se 0, bateria OK
    
    ; Bateria cheia — desliga carregador
    cbi     PORTB, PB5
    rjmp    LOOP_POLLING    ; 🔴 volta imediatamente — sem descanso!

BATERIA_OK:
    ; Continua carregando
    sbi     PORTB, PB5
    rjmp    LOOP_POLLING    ; 🔴 volta imediatamente — sem descanso!

; Resultado: CPU a 100% o tempo todo
; Consumo: ~15mA contínuos só no microcontrolador