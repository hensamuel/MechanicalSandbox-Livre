# MechanicalSandbox Livre

Sandbox mecânico 3D experimental, offline, para Android — by HS_Artist. Licença The Unlicense.

## 0.1.0-dev — protótipo

- Oficina 3D com câmera orbital e deslocamento, zoom e grade de 0,25 m.
- Catálogo de oito peças com modelos procedurais: bloco, viga, roda, engrenagem, motor, bateria, hélice e display.
- Engrenagens de 8, 12, 16, 20, 24 ou 32 dentes; transmissão ideal com razão de dentes e inversão no engrenamento.
- Cabos lógicos bateria → motor, eixos, engrenamento, correias, correntes, cordas sob tensão e sinal de RPM.
- Corpos rígidos, gravidade, pausa, fixação, exclusão, rotação, elevação e salvamento local de uma oficina.
- Exemplo de transmissão de 120 RPM para −60 RPM.
- Controles de toque por emulação de mouse; arrastar orbita a câmera, tocar posiciona ou seleciona.
- Limite inicial conservador de 180 peças, sem sombras, 60 ticks/s, renderizador Compatibility.

**Limitações:** rotores fixos com animação cinemática, sem torque físico, dentes em contato, circuito elétrico completo, consumo de bateria, impulso da hélice ou malha de correias/correntes. Conexões explícitas e direcionais; ciclos e múltiplas entradas não são suportados. A roda é um corpo físico passivo. Corda é uma restrição elástica unilateral, não uma corda segmentada. A cena de exemplo substitui o mundo atual; salve antes. Sem testes de desempenho no A15 ainda.

## Executar

Godot 4.4.1 (editor padrão, sem .NET). Abra project.godot e execute F6/F5 (F5 usa a cena principal).
Para exportar APK, instale os templates da mesma versão, configure JDK 17 e SDK Android conforme documentação do Godot 4.4. Use o preset Android, arm64-v8a.
```sh
mkdir -p build
godot --headless --path . --editor --import
godot --headless --path . --export-debug Android build/MechanicalSandbox-Livre.apk
```
No GitHub Actions, o workflow de validação e APK é experimental.
Veja [roteiro](docs/ROTEIRO.md).
