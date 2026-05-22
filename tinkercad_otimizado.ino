/*
 * =====================================================
 * CÓDIGO 2 — INTERRUPÇÕES + SLEEP (Bom)
 * EV Challenge 2026 — Controlador de Eletroposto
 * Adaptado para Tinkercad / Arduino Uno
 * =====================================================
 * Circuito (igual ao anterior):
 *   - Potenciômetro: pino central → A0, bordas → 5V e GND
 *   - LED + resistor 220Ω: pino 13 → resistor → LED → GND
 *
 * NOTA: O Tinkercad não simula o sleep mode visualmente,
 * mas o código demonstra toda a lógica de ISR e os
 * registradores reais do ATmega328P.
 * =====================================================
 */

#include <avr/interrupt.h>  // Necessário para ISR() e sei()

#define PINO_RELE   13
#define TENSAO_MAX  200

// Variável volatile: compartilhada entre main e a ISR
// 'volatile' impede o compilador de otimizá-la (cache em registrador)
volatile bool hora_de_ler = false;   // flag setada pela ISR do Timer

// ──────────────────────────────────────────────────────────
// ISR DO TIMER 1 — equivale ao __vector_11 do assembly
// Executa 1x por segundo (configurado no setup)
// ──────────────────────────────────────────────────────────
ISR(TIMER1_COMPA_vect) {
  // ── Assembly: push r1 / push r0 / in r0, 0x3f ──────────
  // O compilador gera automaticamente o prólogo da ISR:
  // salva SREG e registradores na pilha (push)
  // Isso preserva o estado da CPU — quando a ISR acabar,
  // a CPU volta exatamente de onde parou

  // ── Assembly: ldi r24, 0x01 ────────────────────────────
  // LDI = Load Immediate — carrega 1 em r24

  // ── Assembly: sts 0x0100, r24 ──────────────────────────
  // STS = Store to SRAM — escreve 1 na variável hora_de_ler
  hora_de_ler = true;

  Serial.println("");
  Serial.println("[TIMER ISR] sts hora_ler, 0x01 → flag setada!");
  Serial.println("[TIMER ISR] reti → CPU volta a 'dormir'");

  // ── Assembly: pop r24 / pop r0 / out 0x3f, r0 / reti ──
  // O compilador gera o epílogo: restaura SREG e registradores
  // RETI: retorna da ISR E re-habilita as interrupções
}

// ──────────────────────────────────────────────────────────
// SETUP — equivale ao início do main() no assembly
// ──────────────────────────────────────────────────────────
void setup() {
  // ── Assembly: sbi 0x04, 5 ──────────────────────────────
  pinMode(PINO_RELE, OUTPUT);

  Serial.begin(9600);
  Serial.println("=== SISTEMA COM INTERRUPCOES + SLEEP ===");

  // ── Assembly: call timer_init ───────────────────────────
  // Configura Timer1 em modo CTC com prescaler 1024
  // Para 16MHz: 16.000.000 / 1024 / (15624+1) = 1 Hz = 1x/segundo
  TCCR1A = 0;                          // modo CTC
  TCCR1B = (1 << WGM12) |             // CTC mode
           (1 << CS12)  |             // prescaler 1024 (bit CS12=1)
           (1 << CS10);               // prescaler 1024 (bit CS10=1)
  OCR1A  = 15624;                     // valor de comparação = 1 segundo
  TIMSK1 = (1 << OCIE1A);            // habilita interrupção por comparação

  Serial.println("Timer1 configurado: 1 disparo por segundo");
  Serial.println("Assembly: OCR1A = 15624, TIMSK1 |= (1<<OCIE1A)");

  // ── Assembly: sei ──────────────────────────────────────
  // SEI = Set Enable Interrupts
  // Seta bit I do SREG — habilita interrupções globais
  sei();
  Serial.println("Assembly: sei → interrupcoes globais habilitadas");
  Serial.println("----------------------------------------");
  Serial.println("CPU entrando em modo de baixo consumo...");
  Serial.println("Aguardando Timer ISR (1x por segundo)");
  Serial.println("----------------------------------------");
}

// ──────────────────────────────────────────────────────────
// LOOP — equivale ao loop while(1) do main() no assembly
// A CPU "dorme" aqui quase todo o tempo
// ──────────────────────────────────────────────────────────
void loop() {

  // ── Assembly: sleep ────────────────────────────────────
  // No Tinkercad não tem sleep real, mas no ATmega328P real:
  // SMCR = (1<<SE) → habilita sleep
  // A instrução sleep coloca a CPU em IDLE mode
  // Consumo cai de ~12mA para ~0.7mA

  // ── Assembly: lds r24, hora_ler ────────────────────────
  // Verifica se o timer acordou a CPU
  if (!hora_de_ler) {
    // ── Assembly: breq 0x116 (volta ao sleep) ────────────
    // Flag está em 0 → nada a fazer → volta a dormir
    // No Tinkercad simulamos com um delay curto
    delay(100);
    return;   // equivale ao rjmp de volta ao sleep
  }

  // ── Assembly: sts hora_ler, 0 ──────────────────────────
  // Limpa a flag — já processamos o sinal do timer
  hora_de_ler = false;
  Serial.println("[MAIN] lds r24, hora_ler → flag = 1, processando...");
  Serial.println("[MAIN] sts hora_ler, 0x00 → flag limpa");

  // ── Assembly: ori r24, 0x40 / sts ADCSRA, r24 ──────────
  // Inicia conversão ADC (bit ADSC=1)
  // No Tinkercad: lemos diretamente com analogRead
  int leitura_bruta = analogRead(A0);
  int tensao = 255 - (leitura_bruta >> 2);   // converte 10bit → 8bit

  Serial.println("[ADC ISR] lds r24, ADCL → conversao concluida");
  Serial.print("[ADC ISR] cpi r24, 0xC8 → tensao = ");
  Serial.print(tensao);
  Serial.print(" | limite = 200 | ");

  // ── Assembly: brcs +14 / cbi ou sbi ────────────────────
  if (tensao >= TENSAO_MAX) {
    // ── Assembly: cbi 0x05, 5 ────────────────────────────
    // CBI → PORTB bit 5 = 0 → relé DESLIGADO
    digitalWrite(PINO_RELE, LOW);
    Serial.println("BATERIA CHEIA!");
    Serial.println("[ADC ISR] cbi 0x05, 5 → LED APAGADO");
  } else {
    // ── Assembly: sbi 0x05, 5 ────────────────────────────
    // SBI → PORTB bit 5 = 1 → relé LIGADO
    digitalWrite(PINO_RELE, HIGH);
    Serial.println("carregando...");
    Serial.println("[ADC ISR] sbi 0x05, 5 → LED ACESO");
  }

  // ── Assembly: reti (fim da ISR_ADC) ────────────────────
  Serial.println("[ADC ISR] reti → CPU volta a dormir");
  Serial.println("----------------------------------------");

  // Aguarda próximo ciclo (no sistema real, a CPU dorme aqui)
  delay(200);
}
