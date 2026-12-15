# Fase V — expansão unificada (revisão 1 experimental)

Base: native-core, 1d7b9f2. Distribuição e versão estável continuam adiadas.

## Implementado nesta revisão
- 3.1: engrenagem helicoidal com ângulo e sentido configuráveis, engrenamento cinemático; catraca ideal bloqueia transmissão no sentido oposto no mesmo passo do solver; rolamento ideal com carcaça vazada e transmissão de eixo. Não simula contato dente a dente, carga axial ou atrito de rolamentos sob carga.
- 3.2: motor de passo alimentado por circuito, curva simplificada de torque/velocidade e passo visual configurável; RPM médio contínuo (não simulação eletromagnética nem pulsos físicos). Sensores de corrente e tensão conectados por sinal a um componente elétrico; saída normalizada pelo ganho, com atraso de um tick.
- 3.5: memória analógica com captura na borda de subida (conectar primeiro dados, depois relógio), multiplexador 2:1 (conectar dados A, B e seletor nessa ordem; acima de 0,5 seleciona B). O grafo permanece acíclico. Valor e estado do relógio persistidos.
- 3.7: leme passivo, força lateral proporcional à velocidade transversal ao quadrado, e hélice aquática com empuxo somente submersa, limitado pela potência mecânica disponível. Aproximações para sandbox; não CFD.
- Catálogo nativo passa de 85 para 95 IDs. Teste do catálogo nativo usa tamanho dinâmico na ponte; fixture GDScript antiga permanece 85. Novas propriedades são opcionais na leitura .msl e validadas. Não alterado o limite de peças.
- Novas regressões de transmissão, catraca, automação, sensor e geometria. Compilação e testes da ponte dependem da CI; Android físico ainda não verificado.

## Restante do escopo original (não concluído)
3.1 juntas universais reais, tensionadores e rolamento físico; 3.2 conversores e fontes; 3.3 direção, pneus, transmissão veicular; 3.4 polias/correntes/cabos com contato e içamento avançado; 3.5 gráficos e circuitos complexos; 3.6 retorno hidráulico explícito e pneumática; 3.7 rotores e dinâmica aquática/aerodinâmica avançada; 3.8 expansão espacial/cavernas/mineração volumétrica; 3.9 editor paramétrico extensível; 4.0 revisão de escala, máquinas e arquitetura.

Não marcar a Fase V como concluída; esta revisão é o primeiro incremento integrado.

## Revisão 2 — escala e arquitetura (4.0 parcial)
- Busca no catálogo por índice imutável, em vez de percorrer as 95 entradas a cada consulta.
- Ordens topológicas de sinais e propagação de carga mecânica cacheadas, com avaliação iterativa (sem recursão nesses dois caminhos). A ordem das portas continua sendo a ordem de inserção das conexões.
- Regressões com duas cadeias de 12.000 peças, sem limite artificial novo. São testes de núcleo, não previsão de FPS nem de capacidade gráfica. Busca de caminhos de alimentação e demais solvers ainda precisam de revisão de escala.

## Revisão 3 — expansão de sistemas
- Corrigido teste de prévia que esperava 85 peças. Catálogo: 105 peças. Motor brushless CC simplificado, fonte com reserva finita, indutor RL nodal, PID (duas entradas ordenadas: referência e medição; grafo ainda acíclico), transmissão variável, embreagem progressiva, tensionador com mola, rotor, superfície de controle e peça estrutural paramétrica com abertura e colisões compostas. Junta universal com dois graus de liberdade angulares. Rotor e superfície reutilizam modelos aerodinâmicos aproximados. Fonte não cria energia infinita.
- Circuitos: orçamento global 65.536 nós, 262.144 elementos, limite de 128 nós por ilha densa; ilhas independentes podem superar 32 nós globais. Regressão de 40 circuitos independentes. Não é solver esparso.
- Testes adicionados, execução de CI ainda necessária. Ainda pendem modelos físicos completos, editor de geometria arbitrária, mundo infinito e demais itens da lista original.

## Revisão 4 — sobrevivência e hidráulica
- Construção de casas e baús com custo, verificação de terreno e alcance; baús de 256 itens com depósito/retirada conservativos e persistência; domesticação de lobos com carne e comportamento de acompanhamento. Índice espacial de obstáculos para evitar busca quadrática de obstáculos na IA. Modelo .msl v5 lê também v1–v4; entidades legadas de 8/9 campos preservadas. Não é navegação completa nem mundo expansível.
- Válvula proporcional e cilindro hidráulico com retorno explícito para o reservatório de origem: sem retorno válido o cilindro não se move. Reutiliza o modelo de uma câmara e conserva volume; não é cilindro de duas câmaras com pressões independentes. Catálogo: 107 peças. Testes de conservação, baú e domesticação.

## Revisão 5 — veículos, cabos e instrumentação
- Controlador Ackermann com entre-eixos, bitola, lado e ângulo configuráveis (usar dois controladores e servos para a direção); roda com correção lateral limitada pela aderência e peso, sem modelo de pneu deformável; osciloscópio com 120 amostras em memória e gráfico textual dos 32 pontos mais recentes.
- Removido teto de quatro cordas e dois cabos segmentados: corpos físicos passam a respeitar orçamento de qualidade/plataforma, com fallback explícito ideal. Até 12 guias por cabo ideal. Rompimento de guincho opcional por esforço acima da resistência (campo cable_breakable), limpeza apenas dos nós correspondentes. Ainda não há contato contínuo nos vãos de cabos nem simulação de correntes articuladas. Catálogo 110 peças.

## Revisão 6 — biomas, recursos e agricultura
- Quatro regiões ecológicas determinísticas por semente (pradaria, floresta, rochosa, úmida), com distribuição distinta de recursos e indicação no HUD. Não modifica setores já gerados nem amplia o limite físico do vale. São biomas de povoamento, não nova malha de terreno.
- Areia, argila, vidro, tijolos, aço e fio de cobre; quatro novas receitas. Inventários antigos de 15 itens são preenchidos com zeros na leitura, modelo .msl v6. Depósitos visuais novos. Gamerules de irrigação opcional (poço/água/chuva) e rotina simples de moradores por horário. Sem pathfinding de navegação completa.

## Revisão 7 — redes escaláveis e realimentação
- Alimentação direcional em ordem topológica, com árvore de caminhos escolhidos e correntes acumuladas de trás para frente. Complexidade linear em peças e conexões por tick, sem DFS recursiva nem cópia de rota por carga; mesma prioridade de entrada e corte de fusível no tick de disparo. Regressão de 12 mil peças com duas cargas. Solver nodal permanece separado.
- Atraso explícito de um tick, com estado persistido pelo campo memory_value já existente. Realimentação permitida somente se todo ciclo atravessa um atraso; ciclos combinacionais continuam rejeitados. Permite PID em malha fechada. Catálogo 111.

## Revisão 8 — propulsão e combustível
- Motor térmico abstrato com reserva de energia finita, reservatório inicialmente vazio, linha de combustível exclusiva por motor e divisão proporcional da reserva entre consumidores. Consumo conservador pela potência nominal solicitada e eficiência térmica (não simulação de combustão química ou cilindros individuais); um carvão equivale a 50 kJ de energia de jogo. Abastecimento por ação do painel, debita carvão e exige proximidade em sobrevivência.
- Hélice de passo variável com comando de sinal/canal, inversão e empuxo limitado pela potência mecânica. Catálogo 114. Campos opcionais persistidos no modelo v6, sem quebra de leitura anterior.

## Revisão 9 — solver elétrico esparso
- Para ilhas acima de 128 nós, solver matricial implícito do laplaciano de condutâncias por gradiente conjugado pré-condicionado (Jacobi), com verificação do resíduo real e orçamento de iterações. Ilhas menores preservam o solver denso anterior. Elimina a alocação quadrática e o teto de 128 nós por ilha; orçamento global continua 65.536 nós / 262.144 elementos. Não garante convergência em todos os circuitos mal condicionados; retorna erro sem publicar resultado parcial no núcleo. Não remove a aproximação não linear de seis iterações. Testes de ilha conectada de 1.024 nós, equilíbrio nodal e determinismo entre perfis de CPU.

## Revisão 10 — galerias e veios minerais
- Geração determinística de ramificações e câmara lateral na mina existente, ligadas ao salão central, mantendo teto e camada basal. Ativada nos novos mundos sobrevivência; em criação existe ação explícita no painel de ambiente. Mundos existentes não são regenerados automaticamente. Galerias são persistidas como células escavadas, compatíveis com água, reconstrução localizada de chunks e colapso. Ainda não é sistema de cavernas distribuídas por um mundo infinito.
- Veios de ferro, cobre e carvão por grupos de voxels, com cores e recompensas coerentes na mineração manual e por broca; pedra continua comum. Recompensa da broca entra no inventário do jogador nesta revisão, não num inventário dedicado da máquina. Regressões de determinismo, preservação de teto/bedrock e materiais.
