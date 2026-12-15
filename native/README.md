# MSL Core — 0.1.0-dev
by HS_Artist

Núcleo C++20 independente de engine. Primeira implementação: terreno completo de 2 m, cores, normais, aberturas da caverna e mina, edições, lotes independentes em pool persistente. ABI C v1 permite ligação via GDExtension, JNI ou outro frontend, sem dependência da Godot.

## Compilar no PC
```sh
cmake -S native -B build-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --parallel
ctest --test-dir build-native --output-on-failure
./build-native/msl_bench
```
O benchmark mede somente a geração de terreno (incluindo validação e cópia), não FPS nem solver físico. Perfis 1/2/3/6/8/12 workers conforme CPU disponível, incluindo thread chamadora; resultados de runners compartilhados não representam o G99 ou Xeon.

Android: CI gera biblioteca ARM64 API 26 com NDK fixado. Ainda não há APK nativo, frontend, JNI ou GDExtension conectada. A branch dev conserva o jogo funcional. Não usar bibliotecas desta branch como substituto direto do APK.

## Contrato
A entrada é imutável durante chamada, saída pertence ao chamador, 864 vértices reservados por setor. Setores independentes escrevem em regiões separadas; resultado serial e paralelo deve ser idêntico na mesma arquitetura. Cores e alturas foram portadas das fórmulas GDScript, com comparação automatizada via exportação real de vértices, normais e cores do GDScript em sete setores de referência, incluindo mina vazia, aberturas, margens, edições e borda do vale. Tolerância absoluta de 0,0002. CI também mede os lotes GDScript de 256 setores; comparação preliminar sujeita à variação de runner, diferentes alocações/formato da saída e número de amostras. Benchmark C++ informa quantas threads realmente executaram tarefas. Pool dorme entre lotes, reserva dois processadores nos perfis recomendados; não fixa afinidade ou garante ocupação de todos os núcleos. Limite 32 threads explícitas.

## Decisão de arquitetura
Prioridade: experiência Android, estabilidade, latência de toque, energia e preservação de mundos. Godot continua frontend de referência, Jolt nativo é candidato para comparar o solver; Filament/SDL3 e frontend próprio só após prova de vantagem. Núcleo independente migrará primeiro terreno e depois grafos de transmissão/circuitos e fluidos, com testes de equivalência e medições A/B; nenhum algoritmo pesado deve chamar objetos da engine por vértice. Não reescrever editor e renderização sem evidência de benefício. Linux e Windows são alvos secundários.

Referências:
- https://docs.godotengine.org/en/stable/tutorials/performance/cpu_optimization.html
- https://docs.godotengine.org/en/stable/tutorials/scripting/cpp/about_godot_cpp.html
- https://github.com/jrouwe/JoltPhysics
- https://google.github.io/filament/

## Ponte experimental 2.13.0-native-dev
A branch native-core gera também um APK de teste com GDExtension embutida. godot-cpp 4.5 fixado pelo SHA e ABI compatível com Godot 4.8. O núcleo é compilado estaticamente na ponte, sem dependências de engine nos algoritmos. O caminho de geração imediata de setores chama C++ em lotes, com pool persistente por vale, e converte arrays no chamador. Instalação de malhas, colisões, LOD, pré-cálculo especulativo e restante da simulação continuam como antes. Fallback GDScript se biblioteca/classe ausente ou lote inválido; preferência local em Desempenho. Diagnóstico informa backend e workers participantes. Teste de integração compara dados reais do adaptador e mede tempos incluindo conversões; exportação valida presença da biblioteca ARM64 no APK. Execução física Android ainda precisa ser testada.

## Solver de superfície
Porta a etapa de escoamento de água superficial ao núcleo C++, com API de células/arestas e resultados de profundidade/fluxo. A topologia e os desníveis de passagem são cacheados no adaptador; reconstrução após alteração de terreno ou registro de células. Componentes conexos são independentes, mas cada um mantém exatamente a ordem anterior de arestas para evitar alteração da simulação. O pool é compartilhado com terreno e não há paralelismo forçado em regiões únicas. Fontes fixas, vazão máxima, barreiras e volumes finitos preservados. A opção local de núcleo nativo controla os dois backends, com fallback. Visual, bombas, água subterrânea e caverna ainda usam GDScript. Teste compara 20 passos reais entre backends e valida isolamento, fontes e barreiras no núcleo.

## Transmissão 2.14.0-native-dev
RPM, torque disponível, planetário, diferencial e volante de inércia são calculados em C++ por ilhas de dependência, em ordem topológica, usando snapshots numéricos. Ciclos ou dados inválidos rejeitam o lote antes de aplicar resultados. Relações geométricas e leituras físicas são preparadas na thread da cena. O pool da oficina é compartilhado com o vale; no mapa plano também é utilizado. A mesma preferência local alterna os backends, sem mudar o formato MSL. Forças, contatos, realimentação de carga, circuitos e fluidos permanecem na engine/script. Testes de núcleo comparam execução serial/paralela e a ponte compara RPM/torque da montagem de demonstração. Desempenho da transmissão ainda não medido em hardware físico; a cópia por tick pode custar mais em montagens pequenas.

## Migração unificada 2.15.0-native-dev
Circuitos de dois terminais: seis iterações de condutância nodal com pivoteamento, modelos de diodo/LED e capacitor preservados. Ilhas independentes (terra ideal não acopla matrizes) usam o pool; corrente, estado de componentes e exibição são aplicados na cena. Cabos elétricos simplificados e lógica de controle permanecem GDScript. Hidráulica/pneumática: pressão, vazão, compartilhamento entre atuadores, extensão e consumo de ar calculados por ilhas; forças físicas continuam aplicadas pela Godot. A ponte usa ponteiros dos arrays empacotados durante chamadas síncronas, sem conversão intermediária para objetos da engine no núcleo. Fallback continua disponível.

Água subterrânea: malha de células fixas da caverna e mina escavável usam relaxamento sequencial nativo; gravidade, equalização, limites de volume e ordem de inserção permanecem iguais. O adaptador da mina mantém vizinhos cacheados por revisão da escavação; bombas, chuva e geometria continuam na cena. Os dois passos não são paralelizados internamente, pois a ordem de propagação é parte do modelo atual. Teste de integração compara vinte passos com GDScript, ordem das células e volumes, e adiciona comparações de circuito RC e hidráulica.

### Cache, granularidade e CPU
A topologia nativa agora é cacheada por conteúdo (quantidade de nós e pares de endpoints), não por endereço de memória. Alterações numéricas não reconstroem ilhas; alteração de conexão invalida o cache; ciclo rejeitado não substitui o cache anterior. O contexto mantém buffers da transmissão; a ponte reutiliza vetores de terreno hídrico/transmissão e o adaptador evita arrays temporários por peça. O pool agrupa tarefas pequenas para reduzir operações atômicas e não acorda workers para lotes mecânicos pequenos. O perfil automático preserva 3 workers em móvel e usa 8 em desktop, até 12 em máquinas com 20+ processadores lógicos; desempenho usa 6 móvel, 12 desktop, até 16 em desktop de 20+. Reserva de dois processadores, sem fixar afinidade ou presumir topologia big.LITTLE. Essas escolhas são heurísticas conservadoras, não ajustes medidos no G99 ou Xeon. Diagnóstico inclui reconstruções de cache. Novo benchmark CSV mede medianas/P95 em redes sintéticas; não mede custo de interface, ponte nem FPS.

### Calibração inicial
O primeiro benchmark do runner Linux indicou que 180 peças mecânicas, 180 componentes de fluido e 32 nós elétricos isolados são mais baratos em execução serial nativa do que acordando workers. A política passa a considerar tamanho do lote e custo estimado da matriz: abaixo de 512 peças nas redes mecânica/fluida, ou 8000 operações estimadas no circuito, prioriza serial. Redes maiores mantêm paralelismo; as matrizes independentes mais densas também. A água superficial exige ao menos 128 arestas para distribuir ilhas. O pool acorda apenas workers que podem receber um grupo, por condição individual; terreno continua em lotes paralelos. Os limites são provisórios, não um benchmark de aparelho. Incluídos casos maiores (1800 componentes, quatro matrizes de oito nós) para avaliar escalabilidade acima do limite atual da oficina, sem aumentar esse limite ainda. Corrigido o mapeamento ABI dos tipos de fluidos e adicionados testes de pneumática, divisão de vazão e diodo.

### Medição no aparelho
Diagnóstico informa tempos da última chamada de cada solver. O benchmark existente de 20 s exporta agora média de tempo por passo, número de chamadas e chamadas C++ para transmissão, circuitos, fluidos, água superficial, mina e caverna. São tempos medidos na aplicação (incluem preparação, ponte e aplicação de estado; água inclui malhas), não apenas o algoritmo C++. Compare o mesmo mundo, câmera e perfil com Núcleo C++ ligado/desligado. O CI executa o smoke completo com fallback explícito, além do caminho padrão e testes de equivalência.

## 2.16.0-native-dev — experiência no aparelho
Pré-cálculo especulativo do vale usa C++ em contexto serial separado, executado por um worker da Godot, sem criar outras threads nativas. O snapshot de edições é independente; a revisão do terreno ainda invalida lotes antigos. A malha e colisões continuam instaladas na thread da cena. Se a extensão não estiver disponível, usa GDScript. Água usa quatro vértices e seis índices por face; reaproveita a malha enquanto os centros visíveis não mudarem 5 mm desde a última publicação. Volumes, fluxo, colisões e salvamento permanecem exatos. Qualidade visual adaptativa (padrão móvel) respeita teto manual, usa janelas de dois segundos e histerese 2/5 janelas para reduzir/restaurar qualidade. Não ajusta física, FPS alvo, colisões, workers ou salvamentos. Suspende adaptação em menus, perda de foco e benchmark. O relatório inclui perfil efetivo.

Peças passivas sem conexão mecânica não entram no snapshot C++; RPM e torque são zerados como no solver original. Volantes livres, planetárias e motores alimentados continuam ativos. O caminho visual evita redefinir displays ligados por sinal e evita calcular assinaturas de geometria durante a simulação, quando as linhas já serão atualizadas. Alternar backend invalida o pré-cálculo anterior, mantendo comparações mais consistentes.
