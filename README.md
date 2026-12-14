# MechanicalSandbox Livre

Sandbox mecânico 3D offline para Android, em pt-BR — by HS_Artist. The Unlicense.

## 0.2.0-dev — desenvolvimento interno, não é versão final

Oficina com catálogo ampliado, peças procedurais, controles ao vivo de quatro canais (−100% a +100%, canal 0 automático), interruptores, ajustes de RPM/força, massa e escala, junções de solda/pivô/dobradiça/deslizante, rodas acionadas por torque, propulsores, cordas e molas simplificadas, atuador por força elástica, transmissão ideal, bateria com consumo aproximado, sensores e displays, biblioteca local com nomes individuais e reset da simulação. A biblioteca salva toda a oficina como uma engenhoca. Selecione um nome novo para não substituir um arquivo existente.

**Limitações importantes:** esta ainda não é a entrega completa. Não há solver real de circuitos, tensão configurável ainda não afeta corrente, servo anima visualmente sem junta motorizada, gerador simplificado, polias/correntes não têm geometria de transmissão, física de engrenagens ideal, sem fluidos, lógica programável, diferencial, esteiras, histórico, exportação/importação de subconjuntos ou teste de desempenho real. Junções, controles, arquivo e APK precisam ser validados. Consulte docs/ROTEIRO.md para o escopo completo.

## Rodar
Godot 4.4.1, abrir project.godot e F5. Android arm64-v8a via preset Android. GitHub Actions valida e exporta APK experimental; não distribuir.
