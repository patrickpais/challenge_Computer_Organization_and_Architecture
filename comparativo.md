╔══════════════════════════════╦══════════════════════════════╗
║    ❌ POLLING (Ruim)          ║    ✅ INTERRUPT + SLEEP (Bom) ║
╠══════════════════════════════╬══════════════════════════════╣
║                              ║                              ║
║  loop:                       ║  main:                       ║
║    IN   r16, SENSOR    ←──┐  ║    SLEEP          ←──┐       ║
║    CPI  r16, LIMITE       │  ║    ; CPU dorme...    │       ║
║    BRNE loop          ────┘  ║    JMP main      ────┘       ║
║                              ║                              ║
║  CPU ocupada: 100%           ║  ISR_TIMER: (1x por segundo) ║
║  Consumo: ~15mA              ║    START_ADC                  ║
║  Calor gerado: alto          ║    RETI   ; volta a dormir   ║
║                              ║                              ║
║                              ║  ISR_ADC: (só quando pronto) ║
║                              ║    LER RESULTADO             ║
║                              ║    DECIDIR ligar/desligar    ║
║                              ║    RETI   ; volta a dormir   ║
║                              ║                              ║
║                              ║  CPU ocupada: < 0.1%         ║
║                              ║  Consumo: ~0.1mA             ║
╚══════════════════════════════╩══════════════════════════════╝