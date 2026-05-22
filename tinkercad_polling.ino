/*
 * =====================================================
 * CÓDIGO 1 — POLLING (Ruim)
 * EV Challenge 2026 — Controlador de Eletroposto
 * Adaptado para Tinkercad / Arduino Uno
 * =====================================================
 * Circuito:
 *   - Potenciômetro: pino central → A0, bordas → 5V e GND
 *   - LED + resistor 220Ω: pino 13 → resistor → LED → GND
 * =====================================================
 */

#define PINO_RELE   13    // PB5 — controla o relé do carregador
#define TENSAO_MAX  200   // 200/255 × 5V ≈ 3.92V (limite de bateria cheia)
                          // No Tinkercad: potenciômetro em ~78% do curso

void setup() {
  // ── Equivalente Assembly: sbi 0x04, 5 ──────────────────
  // SBI = Set Bit in I/O register
  // DDRB |= (1<<DDB5) → pino 13 como saída
  pinMode(PINO_RELE, OUTPUT);

  Serial.begin(9600);
  Serial.println("=== SISTEMA POLLING INICIADO ===");
  Serial.println("Instrucao Assembly: sbi 0x04, 5 (DDRB)");
  Serial.println(">>> Pino 13 configurado como SAIDA (rele)");
  Serial.println("");
  Serial.println("AVISO: CPU trabalha 100% do tempo!");
  Serial.println("Sem sleep mode. Sem interrupcoes.");
  Serial.println("----------------------------------------");
}

void loop() {

  // ── Equivalente Assembly: call 0x8e (adc_ler) ──────────
  // ⚠️ POLLING: loop interno do ADC até conversão terminar
  // CPU trava aqui — não faz mais nada enquanto espera
  // No AVR real: sbrc r24, 6 / rjmp .-8 em loop infinito
  int leitura_bruta = analogRead(A0);   // retorna 0–1023

  // Converte de 10 bits (0-1023) para 8 bits (0-255)
  // No AVR real lemos só o ADCL (8 bits menos significativos)
  // Equivalente: lds r24, 0x0078 (ADCL)
  int tensao = 255 - (leitura_bruta >> 2);      // divide por 4

  // ── Equivalente Assembly: cpi r24, 0xC8 ────────────────
  // CPI = Compare with Immediate
  // Compara r24 com 200 (0xC8) — seta flags do SREG
  Serial.print("[POLLING] cpi r24, 0xC8 → ADC lido = ");
  Serial.print(tensao);
  Serial.print(" | Limite = 200 | Status: ");

  // ── Equivalente Assembly: brcs .+4 ─────────────────────
  // BRCS = Branch if Carry Set (pula se r24 < 200)
  if (tensao >= TENSAO_MAX) {

    // ── Equivalente Assembly: cbi 0x05, 5 ──────────────
    // CBI = Clear Bit in I/O register
    // PORTB &= ~(1<<PB5) → pino 13 LOW → relé DESLIGADO
    digitalWrite(PINO_RELE, LOW);
    Serial.println("BATERIA CHEIA!");
    Serial.println("  >> Assembly: cbi 0x05, 5 (PORTB) → LED APAGADO");

  } else {

    // ── Equivalente Assembly: sbi 0x05, 5 ──────────────
    // SBI = Set Bit in I/O register
    // PORTB |= (1<<PB5) → pino 13 HIGH → relé LIGADO
    digitalWrite(PINO_RELE, HIGH);
    Serial.println("carregando...");
    Serial.println("  >> Assembly: sbi 0x05, 5 (PORTB) → LED ACESO");
  }

  // ── Equivalente Assembly: rjmp .-12 ────────────────────
  // RJMP = Relative Jump — volta ao início do loop()
  // ⚠️ CPU NUNCA DORME — próxima iteração começa imediatamente!
  Serial.println("  >> Assembly: rjmp .-12 → VOLTA AO INICIO (sem pausa!)");
  Serial.println("----------------------------------------");

  // Pequeno delay só para o Serial Monitor ficar legível no Tinkercad
  // No AVR real NÃO existe esse delay — o loop é contínuo e muito mais rápido
  delay(500);
}
