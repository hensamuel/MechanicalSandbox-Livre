# Roteiro técnico e de mecânicas

Prioridade: diversão livre, uso offline, toque e estabilidade no Galaxy A15 4G (Helio G99/Mali-G57). Metas, não resultados medidos: 60 FPS em oficinas pequenas; modo econômico de 30 FPS; orçamento de CPU física separado do gráfico. Compatibilidade OpenGL ES 3; evitar sombras dinâmicas, materiais complexos e muitas chamadas de desenho. Não exigir internet ou conta.

## Sistemas e peças
| Família | Itens e propriedades |
|---|---|
| Estrutura | placas, vigas, cantoneiras, tubos, armações, blocos, contrapesos, materiais, massa, atrito, rigidez, escala, cor |
| Junções | solda removível, parafuso, dobradiça, rolamento, pivô, junta universal, slider, molas, amortecedores, batentes |
| Rotação | eixos, engrenagens retas/cônicas/helicoidais, cremalheira, sem-fim, planetária, embreagem, freio, diferencial, catraca, manivela, polias |
| Transmissão | correntes, correias abertas/cruzadas, cabos, roldanas, guincho, tensionador, esteira, relação e perdas |
| Atuação | motores DC/AC simplificados, servo, motor de passo, atuador linear, pistão hidráulico/pneumático, volante de inércia |
| Eletricidade | bateria com carga e tensão, gerador/dínamo, fonte, fios, interruptores, fusíveis, relés, diodos, resistores, capacitores, conversores |
| Lógica | portas, temporizador, contador, PWM, multiplexador, memória, controlador programável opcional, comando manual |
| Sensores | distância, contato, RPM, torque, corrente, tensão, temperatura, giroscópio, aceleração, posição, pressão |
| Visualização | LEDs, lâmpadas, displays numéricos, indicadores, medidores analógicos, gráfico de sinais |
| Veículos | rodas configuráveis, pneus, direção, suspensão, transmissão, esteiras, hélice, rotor, ventilador, leme, asa simplificada, flutuadores |
| Fluidos (posterior) | reservatório, bomba, tubulação, válvula, pressão e fluxo aproximados, pistão |
| Ambiente | gravidade variável, vento, água simplificada, piso com atrito, obstáculos, massas de teste |

## Arquitetura
- Peças data-driven com ID estável, dimensões, portas mecânicas/elétricas e propriedades. Renderização separada da simulação. Malhas simples cacheadas e MultiMesh.
- Solver de transmissão por componentes conectados, com razão, sentido, torque, inércia, perdas e detecção de redes conflitantes. Dentes detalhados visuais; evitar colisão dente a dente por padrão. Juntas físicas para transmitir reação aos chassis; validação de alinhamento dos eixos.
- Circuitos DC por nós, tensão/corrente/resistência, energia em joules e limites; não confundir portas de sinal com alimentação. Solver por componentes sujos, frequência inferior à física se necessário.
- Cordas e correntes: restrições de distância ou segmentos limitados, correias por razão/escorregamento e representação visual.
- Montagens rígidas compostas e sleeping; evitar um corpo físico independente por parafuso. Restrições e motores no passo fixo.
- Armazenamento local versionado: mundos múltiplos, modelos de engenhocas, exportação local, undo/redo, cópia, agrupamento, autosave e recuperação.
- Interface paisagem, barra de ferramentas por categoria, busca, inspeção de propriedades, encaixe, arrastar, manipulação 3 eixos, gizmos, multisseleção, duplicação, zoom/pinça, câmera livre, modo construção/execução, botão de reset da simulação, perfis de desempenho.
- Testes unitários de razão, sentido, ciclos, energia e serialização; cenas de benchmark com 25/100/250 peças, monitor de FPS e frame time.

## Etapas
1. 0.1.0-dev: oficina, catálogo inicial, grafo ideal, física básica e persistência (protótipo).
2. 0.2: editor com encaixes 3D, juntas, histórico, propriedades e chassis compostos.
3. 0.3: transmissão de torque física, rodas acionadas, motores com curva, frenagem, suspensão.
4. 0.4: circuito elétrico, sensores, lógica, displays, energia e controle.
5. 0.5: correias/correntes/cordas físicas otimizadas, hélices/veículos.
6. Expansões: pneumática, hidráulica, ambiente, personalização de peças e ferramentas avançadas.

Não implementar todos os sistemas de uma vez: cada etapa deve ter uma cena de teste e ser jogável.

## Avanço 0.5.0-dev
Painel multitoque com dois joysticks e quatro controles, posição e tamanho persistentes, caixa de redução, correia cruzada e esteira de tração aproximada. Não simula dentes ou elos de esteira individualmente; usa força limitada em contato com superfície. Próximos: pressão e fluxo, diferencial, servo físico, encaixes, circuitos nodais e usabilidade Android.

## Avanço 0.6.0-dev
Circuitos simplificados de pressão/vazão de ar e óleo com reservatórios, fontes elétricas, válvulas, cilindros, manômetros e força entre corpos. PWM, contador, filtro RC de sinais e diodo. Ainda pendentes: circuito nodal completo, diferencial, planetária, servo físico, encaixes e refinamento do editor. Não é simulador de engenharia.

## Avanço 0.7.0-dev
Diferencial e planetária cinemáticos, servo com articulação física, encaixe por face, atrito/elasticidade e cor. Pendentes: solução completa de torque e eletricidade nodal, gizmos e dimensões independentes, engrenagens especiais, autosave e testes em dispositivo.

## Avanço 0.8.0-dev
Engrenagens especiais, mecanismos lineares e amortecedor; seleção e transformação de conjunto, dimensões independentes estruturais, gestos de câmera e recuperação automática. Gizmos arrastáveis, malhas paramétricas de dentes, solver de torque/circuitos e refinamento mobile continuam pendentes.

## Avanço 0.9.0-dev
Gizmo de arrasto, busca, engrenagens ajustáveis, orçamento de torque, medidores e perfis de desempenho. Pendentes: circuito nodal, torque com carga realimentada, revisão de interface completa, benchmark físico e testes Android interativos.

## Avanço 1.0.0-dev
Circuitos nodais CC opcionais e controlador programável limitado, exemplo integrado, realimentação experimental de carga. Pendentes: validação interativa Android, interface e ergonomia, robustez de circuitos não lineares, física e benchmarks reais. Não é release estável.

## Avanço 1.1.0-dev
Menus agrupados e escolha direta de ferramentas/conexões, cinco exemplos, diagnóstico, cache de malhas e melhorias visuais de conexões. Validação física em Android e revisão de ergonomia continuam necessárias antes de marcar estável.

## Avanço 1.2.0-dev
Terrenos estáticos, pintura/material, juntas configuráveis e exemplo de veículo. Próximos: apresentação visual do catálogo, tela inicial, revisão de toque e validação em dispositivo. Não é versão estável.

## Avanço 1.3.0-dev
Tela inicial, catálogo visual com prévia rotativa única, favoritos/recentes, colocação com fantasma e inspeção em execução. Próximos: testes de toque no aparelho, robustez de salvamentos, perfis de cenário e otimização medida.

## Avanço 1.4.0-dev
Vale aberto finito, rio com correnteza e empuxo, caverna atravessável, elementos de cenário destrutíveis, resistência e danos a peças com detritos limitados, persistência e exploração por câmera. Pendentes: terreno escavável/voxel, streaming de setores, cavernas ramificadas, água avançada, avatar opcional e benchmark físico Android.

## Avanço 1.5.0-dev
Terreno editável por altura, reconstrução localizada de malha/colisão, escavação/aterro manual, broca acionada por transmissão e persistência/reset. Pendentes: terreno volumétrico com túneis, setores sob demanda, avatar, clima, juntas quebráveis e avaliação no aparelho.

## Avanço 1.6.0-dev
Personagem explorável, ciclo de dia/noite, clima e juntas quebráveis. Terreno volumétrico, streaming, ferramentas de transporte de materiais, lagos e avaliação Android ainda pendentes.

## Avanço 1.7.0-dev
Mina volumétrica localizada, túneis e fragmentos físicos, ferramenta de interação manual, persistência e reset. Pendentes: garras/caçambas, lagos, streaming, estabilidade/deformação geológica, ergonomia e benchmark Android.

## Avanço 1.8.0-dev
Garra, caçamba, esteira transportadora e lago. Pendentes: streaming, estabilidade geológica, contato articulado real da garra, água dinâmica, benchmark Android.

## Avanço 1.9.0-dev
Guincho, gancho, cabo de içamento e colisões seletivas opcionais. Pendentes: streaming integral, mapa ampliado, desmoronamentos, água dinâmica, corda segmentada, benchmark no Android.

## Avanço 2.0.0-dev
Vale opcionalmente ampliado, streaming de malha/colisão de terreno e preservação de setores de máquinas. Correção de setor vazio. Pendentes: importação/exportação de arquivos, água dinâmica, desmoronamentos, streaming de objetos, cordas segmentadas e desempenho real Android.

## Avanço 2.1.0-dev
Inundação superficial opcional, água armazenada e fluxo entre células, persistência, visualização e integração à física aquática. Pendentes: água volumétrica subterrânea, desmoronamentos, cordas segmentadas, exportação/importação e benchmark Android.

## Avanço 2.2.0-dev
Paralelização de geometria, perfis de CPU locais, diagnóstico, layout adaptativo inspirado em One UI. Pendentes: profiling no G99 e outros SoCs, commit incremental de malhas, desmoronamentos, cordas segmentadas e inundação subterrânea. Manter APK offline e Android arm64 como alvo inicial para uso pessoal/amigos.

## Avanço 2.3.0-dev
Pacote portátil, validação e escrita protegida, streaming de cenário, reutilização de vértices e métricas. Pendentes: testes em Android físico, compartilhamento nativo, integração incremental de malhas, cordas segmentadas, desmoronamentos e inundação subterrânea.

Pré-cálculo assíncrono especulativo de terreno implementado, com cache limitado e descarte por revisão. Ainda pendente a integração de malhas por orçamento de tempo; não comprometer colisões sob máquinas.

## Avanço 2.4.0-dev
Desmoronamento por conectividade, cordas segmentadas, bomba ambiental e transferência de volume. Pendentes: estabilidade por tensões, polias reais e cabo de guincho segmentado, água subterrânea, benchmark e interface final para Android.

Exemplos e benchmark de 20 s implementados; primeira rodada de medições físicas ainda pendente.

## Avanço 2.5.0-dev
Água volumétrica simplificada na mina com conservação, gravidade e drenagem/bombeamento entre meios. Pendentes: entradas naturais, caverna separada, pressão, polias e guincho segmentado.

Perfis gráficos independentes e ergonomia local implementados. Culling inicial de detalhes de folhagem, sem LOD de malha de terreno. Teste físico em telas Galaxy A/S e outras proporções continua pendente.

## Avanço 2.6.0-dev
Rotas guiadas de guincho e propriedades de cordas físicas. Pendentes: contato tangencial, atrito, cabo de comprimento variável com segmentos, vantagem mecânica real, revisão de integração e teste em hardware.

## Avanço 2.7.0-dev
LOD visual com bordas coincidentes e colisões intactas, cache de topologia, redução de atualização em edição e diagnóstico de conexões. Pendentes: cabo de guincho segmentado, contato real de polias, testes físicos, revisão de UX e distribuição.

## Avanço 2.8.0-dev
Gerenciamento individual de conexões, ordem de guias, seleção por conectividade, alinhamento/transformações e validação estrutural ampliada. Pendentes: cabo segmentado variável, revisão semântica de importação, teste Android físico e versão candidata.

## Avanço 2.9.0-dev
Cabo variável experimental com nós de colisão e forças por vão, opção ideal preservada, limites e persistência. Pendentes: contato contínuo dos vãos, guias com contato tangencial, ajuste de estabilidade em hardware e revisão geral de distribuição.

## Avanço 2.10.0-dev
Validação semântica prévia, restauração sem perda silenciosa, recuperação com integridade e prévia da biblioteca. Checklist Android físico definido; publicação estável depende de execução em hardware, assinatura estável e correções identificadas.

## Avanço 2.11.0-dev
Chuva com acúmulo opcional, reservatório finito da caverna, drenagem por bombas entre os três meios e exemplo. Pendentes: escoamento natural pelas entradas, pressão ascendente, infiltração/erosão, estabilidade em aparelhos e assinatura de distribuição.

Infraestrutura de distribuição privada: assinatura de teste persistente opcional, checksums e metadados do APK, logs de validação. Chave ainda depende de configuração privada pelo proprietário.

## Avanço 2.12.0-dev
Suspensão prismática com manga e dobradiça separada, quatro sensores e dois exemplos. Pendentes: direção articulada, contato realista de pneus, refinamento de peças repetidas e validação no aparelho.

Detalhes repetidos agrupados via MultiMesh, pintura das malhas móveis corrigida e escala de sensores preservada na restauração. Ganhos de FPS ainda precisam ser medidos.
