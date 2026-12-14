# MechanicalSandbox Livre

Sandbox mecânico 3D offline para Android, em pt-BR — by HS_Artist. The Unlicense.

## 0.3.0-dev — desenvolvimento interno, não é versão final

- Oficina 3D, 34 tipos de peças, modelos procedurais, editor de posição/rotação/escala/massa, histórico de 30 estados, grade, câmera, perfil 30/60 FPS.
- Controles ao vivo: quatro canais analógicos de −100% a +100%, modo automático, interruptores e propriedades editáveis durante simulação.
- Biblioteca local com salvamentos nomeados de mundos e montagens conectadas, inserção de montagens com IDs remapeados, reset.
- Juntas físicas, rodas com torque, propulsores, cordas, molas, atuadores e transmissão ideal por grafo, engrenagens, polias, correntes, freios, embreagens, volantes.
- Modelo elétrico direcional com tensão, resistência série aproximada, carga, fusíveis, relés, temporizadores, lógica E/OU/NÃO/XOR, display e medidor de corrente.
- Gravidade, vento, sustentação e flutuação aproximadas.
- CI com teste de integração para catálogo, transmissão, controles, seleção de montagem e serialização.

**Limitações:** ainda em construção. Não há circuito nodal completo, torque reativo entre engrenagens, servo físico, malha animada de correias/correntes, mecanismos planetários/diferencial, esteiras, hidráulica/pneumática, programação arbitrária, editor completo de materiais, importação externa ou perfil medido em celular. As aproximações não são física de engenharia. Leia docs/ROTEIRO.md. Não considerar esta versão uma entrega completa.

## Rodar
Godot 4.8 Stable, abrir project.godot e F5. Android arm64-v8a via preset Android. GitHub Actions valida e tenta exportar APK experimental com templates 4.8, JDK 17 e Android SDK 36. A migração ainda precisa passar pelo CI.
