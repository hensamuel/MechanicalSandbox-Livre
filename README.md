## 3.0.0-world-dev — expansão de mundo vivo

Fase IV experimental: criação e sobrevivência, inventário, fabricação, agricultura, animais, moradores e comércio, regras do mundo. Sem teto de 250 peças; limites de memória e formato permanecem. Não é uma beta ou distribuição pública.

## 2.24.0-phase3-dev — mundo e desempenho

Streaming físico prioritário, LOD visual, cenário persistente, geologia, balanço hídrico, buffers reutilizáveis, 250 peças e perfis de CPU/GPU. Diagnóstico CSV em jogo e benchmark de oficina. Metas de 60/30 FPS são alvos, não resultados medidos no Android.

## 2.22.0-phase2-dev — experiência de construção

Modelagem procedural do catálogo, cache, colisões compostas, animações, prévia de colocação, editor de grupos, bloqueios, padrões e interface categorizada inspirada em One UI. Versão experimental; veja os testes em Actions e as limitações em [migração C++](docs/MIGRACAO_CPP.md).

# MechanicalSandbox Livre

Sandbox mecânico 3D offline para Android, em pt-BR — by HS_Artist. The Unlicense.

## 2.19.0-phase1-dev — desenvolvimento C++

A aplicação isolada `native_app` é implementada em C++20, com Godot para cena, física e exportação. Catálogo de 85 peças, 32 conexões e formato .msl; pacote Android experimental separado. Fase I: arquitetura modular, cache de topologia, testes ASan/UBSan, guincho segmentado, energia, contabilidade de fluidos, codec e migração, painel persistente e seletor nativo. Não é paridade integral nem simulador de engenharia. Veja [migração](docs/MIGRACAO_CPP.md), [teste Android](docs/TESTE_ANDROID.md) e [Actions](../../actions). A versão original permanece preservada.

## Histórico: 2.16.0-native-dev — desenvolvimento experimental

A branch `native-core` integra o núcleo C++20 independente à Godot: terreno, transmissão, circuitos nodais, hidráulica/pneumática e água. A versão 2.15.0 passou na CI Linux/Windows/Android e gerou APK. A 2.16.0 introduz pré-cálculo nativo, malhas de água indexadas com cache e qualidade visual adaptativa opcional. Testes e APK da nova revisão exigem CI; desempenho em aparelho físico ainda não medido. `dev` permanece preservada. Veja [núcleo nativo](native/README.md) e [teste Android](docs/TESTE_ANDROID.md).

## Histórico: 1.1.0-dev — desenvolvimento interno, não é versão final

- Oficina 3D, 70 tipos de peças, modelos procedurais, editor de posição/rotação/escala/massa, histórico de 30 estados, grade, câmera, perfil 30/60 FPS.
- Controles ao vivo: oito canais analógicos de −100% a +100%, modo automático, alavancas, retorno ao centro, aceleradores, botões momentâneos e interruptores configuráveis (nome, faixa, repouso e inversão), controles locais e propriedades editáveis durante simulação.
- Biblioteca local com salvamentos nomeados de mundos e montagens conectadas, inserção de montagens com IDs remapeados, reset.
- Juntas físicas, rodas com torque, propulsores, cordas, molas, atuadores e transmissão ideal por grafo, engrenagens, polias, correntes, freios, embreagens, volantes.
- Modelo elétrico direcional com tensão, resistência série aproximada, carga, fusíveis, relés, temporizadores, lógica E/OU/NÃO/XOR, display e medidor de corrente.
- Gravidade, vento, sustentação e flutuação aproximadas.
- Catálogo por categoria, câmera orbital/ortográfica/livre/seguimento, câmera embarcada com FOV e inclinação. Apenas uma câmera renderizada por vez.
- Comparador, operações analógicas, sensor de velocidade e inclinação, LED, potenciômetro e sinais bipolares.
- Painel multitoque opcional: dois joysticks de dois eixos, quatro controles independentes, edição de posição e tamanho, retorno ao repouso e persistência. A barra original continua disponível.
- Correias cruzadas com sentido invertido, redução configurável, contorno de correias/correntes e cordas com folga; esteira com malha animada e contato por raio.
- Painel salvo no mundo; montagens inseridas em mundo vazio recuperam seu painel. Em mundo ocupado, os canais são compartilhados com o painel existente, sem sobrescrevê-lo.
- CI com teste de integração para catálogo, transmissão, controles, seleção de montagem e serialização.

**Limitações:** ainda em construção. Não há circuito nodal completo, torque reativo entre engrenagens, servo físico, malha animada de correias/correntes (contornos são estáticos), mecanismos planetários/diferencial, esteiras físicas segmentadas, hidráulica/pneumática, programação arbitrária, editor completo de materiais, importação externa ou perfil medido em celular. As aproximações não são física de engenharia. Leia docs/ROTEIRO.md. Não considerar esta versão uma entrega completa.

## Rodar
Godot 4.8 Stable, abrir project.godot e F5. Android arm64-v8a via preset Android. GitHub Actions valida e tenta exportar APK experimental com templates 4.8, JDK 17 e Android SDK 36. A exportação da versão anterior foi validada; a versão atual exige novo CI.

## Sistemas de fluido e eletrônica (0.6)
- Óleo: reservatório → bomba elétrica → válvula → cilindro/manômetro. Retorno de óleo implícito. Ar: compressor → tanque opcional → válvula → cilindro. Pressão, vazão, curso, área e força ajustáveis. Conexão Haste do cilindro transmite força entre corpos; a mangueira não é junta física. Uma entrada por peça, sem ciclos; óleo/ar não se misturam. Modelo simplificado, sem conservação completa de energia ou compressibilidade termodinâmica. Exemplo integrado na barra superior.
- PWM, contador de borda crescente, filtro RC de sinal (não capacitor elétrico) e diodo direcional com queda aproximada de 0,7 V. Sinais lógicos independentes do circuito de potência.
- Testes de pressão, válvula, persistência, incompatibilidade de fluido, contador e filtro.

## Transmissão e construção (0.7)
- Diferencial com entrada e duas saídas cinemáticas, média preservada, viés ajustável e realimentação de duas rodas livres. Não é um solver de distribuição de torque sob carga.
- Planetária com entrada do sol e entrada opcional da coroa (fixa se ausente); saída pelo porta-planetas conforme razão de dentes. Modelos visuais simplificados, sem contato dente a dente.
- Articulação de servo com dobradiça e controle proporcional-derivativo limitado em torque, reação no corpo do servo, ângulo configurável.
- Construção sobre superfícies com passo de grade ajustável, cor, atrito e elasticidade persistentes. Duplicação conserva mais propriedades.

## Construção e mecanismos (0.8)
- Engrenagem cônica, sem-fim, cremalheira, manivela e amortecedor. Conexões ideais de relação e força limitada, sem colisão entre dentes. Saída linear por mola/força orientada, não junta rígida.
- Multisseleção, mover/girar em conjunto, duplicar mantendo conexões internas, dimensões X/Y/Z para blocos/vigas/placas/contrapesos.
- Recuperação automática de edição em dois slots alternados a cada 25 s quando alterada e ao perder foco; recuperação manual confirmada, não sobrescreve oficinas nomeadas. Gestos de câmera de dois dedos.

## Editor e transmissão (0.9)
- Gizmo projetado X/Y/Z para arrastar seleção, movimentar ou girar com grade. Busca global do catálogo. Engrenagem e roda dentada com 8–64 dentes, raio por dente, profundidade e espessura ajustáveis, colisão cilíndrica atualizada.
- Orçamento de torque do motor, repartido por ramificações, multiplicação pela redução e perdas configuráveis; limita torque de rodas e força de esteiras. Não é solver completo de carga ou RPM realimentado. Voltímetro e medidor de torque disponível. Gerador usa RPM do passo anterior.
- Perfis 30/60 FPS, atualização visual de conexões a 15/30 Hz, animações limitadas a 30/60 Hz, grade e linhas opcionais. Sem benchmark real em aparelho. Circuito elétrico permanece direcional simplificado.

## Integração 1.0.0-dev
- Circuito CC nodal opcional (até 32 nós por oficina), terminais +/− ligados a nós/terra, fontes com resistência interna, resistores em série/paralelo, capacitor por Euler implícito, diodo aproximado e transistor comandado por sinal. Cabos simples antigos continuam funcionando, mas não podem misturar-se com terminais no mesmo componente. Não é SPICE; sem AC completo, diodo iterativo aproximado e terra comum.
- Controlador com quatro entradas ordenadas a–d e tempo t, programa limitado de pilha (64 instruções), sem execução de código externo. Exemplo de circuito RC com acionamento controlado.
- Realimentação experimental opt-in de carga de rodas para motor (redução de RPM), não um solver de torque dinâmico completo.

## Acabamento mobile 1.1.0-dev
- Barra superior fixa, menus Oficina/Vista/Controle/Ajustes, atalhos de peça e seleção direta de ferramentas/conexões por categoria. Confirmação para limpar e carregar exemplos. Biblioteca com cinco exemplos, incluindo correia cruzada e sinalização programável.
- Diagnóstico local com contagem de corpos, conexões, nós, avisos estruturais e estimativa de corrente/potência das fontes. Não é um verificador completo de engenharia.
- Malhas primitivas compartilhadas por dimensão (cache limitado), materiais independentes, representação de cabos com folga e marcadores animados nas correias/correntes no perfil fluido. Correção da referência de material emissivo ao pintar lâmpadas. Sem benchmark real em aparelho.

## Ambientes e construção 1.2.0-dev
- Quatro ambientes (plano, obstáculos, rampa, baixa aderência) com colisão estática e seleção persistente; colocação respeita a superfície atingida.
- Pincel de cor/acabamento, aplicação em seleção e quatro predefinições físicas/visuais, além de cor isolada. Rugosidade/metálico ajustáveis; não modifica densidade nem detalhes móveis.
- Juntas com pivô local, eixo para dobradiça/deslizante, limites e controle de colisão. Ajustes aplicados ao iniciar simulação e salvos com a conexão.
- Sexto exemplo: veículo de quatro rodas, dois motores independentes, chassi e câmera, canais 2/4. Teste automatizado verifica ligações, potência e juntas; dirigibilidade real ainda pendente.
- Tela Sobre com versão, licença e crédito by HS_Artist.

## Navegação e catálogo 1.3.0-dev
- Tela inicial local com acesso à oficina, mundos, exemplos e recuperação. Catálogo com uma prévia 3D rotativa do modelo selecionado (um único SubViewport, atualizado quando visível), favoritos e recentes persistentes. Não renderiza 70 miniaturas simultaneamente.
- Prévia de colocação opcional: um dedo posiciona a peça fantasma, solte para construir; dois dedos cancelam a prévia e controlam a câmera. Colisão desativada na prévia e limite de peças respeitado.
- Inspeção de peça em execução, com atualização de RPM, tensão, corrente, torque e pressão. Ainda pendem teste de ergonomia e benchmark físico no Android.

## Vale aberto e destruição 1.4.0-dev
- Novo cenário finito de 192 × 192 m, 64 setores estáticos gerados proceduralmente, colinas, área de construção, rio sinuoso, passagem de caverna com piso/paredes/teto e vegetação/rochas. Todos os setores permanecem carregados nesta versão; não é mapa infinito nem streaming. Câmera livre e atalhos para locais; não há avatar caminhável.
- Rio localizado com nível, corrente, empuxo e arrasto aproximados. Não é simulação volumétrica de água.
- Destruição opcional por impactos reportados pelo motor físico, resistência ajustável, remoção de conexões e juntas da peça quebrada, detritos limitados a 24 com duração de 6 s, cenário destrutível e ferramenta Demolir. Reset restaura o estado anterior à simulação; dano de cenário salvo. Terreno e caverna estáticos ainda não escaváveis. Regeração de vegetação/rochas por semente.
- Testes de setores, rio, abertura de caverna, destruição e restauração. Desempenho, navegabilidade e impactos reais exigem teste no aparelho.

## Escavação 1.5.0-dev
- Pincel de escavação/aterro no vale, raio 2–8 m e profundidade por toque configurável. Alturas em grade de 2 m, desnível máximo de −12/+6 m; reconstrói somente setores afetados, incluindo fronteiras, malhas e colisões. A caverna original é protegida. Não permite túneis arbitrários nem overhangs (heightfield, não voxels).
- Broca rotativa conectável a transmissões, raio/taxa configuráveis, exige RPM e torque e contato com terreno por raio; até duas brocas processadas a cada 250 ms. Alterações persistem, reset da simulação restaura terreno anterior. Rio considera altura editada; sem propagação volumétrica da água. 71 tipos de peças.

## Exploração e ambiente 1.6.0-dev
- Personagem opcional em primeira pessoa no vale, com cápsula física, caminhar, pular, nadar simplificado e lanterna. Controles separados dos canais das máquinas. Retorno à câmera livre e respawn fora do mapa.
- Tempo de dia ajustável e ciclo opcional (1–60 min), limpo/nublado/chuva, iluminação dinâmica simples e chuva visual de 160 partículas no perfil fluido. Não é modelo meteorológico, nem modifica aderência ou nível do rio.
- Juntas quebráveis opcionais com limiar de impulso e separação persistente; deslizante desconsidera deslocamento permitido no eixo. Rompimento preserva os corpos e pode ocorrer sem destruição global. Aproximação por contatos e erro geométrico, não mede forças internas exatas do solver. Reset restaura conexões.

## Mina volumétrica 1.7.0-dev
- Região de mineração 24 × 14 × 24 m com células de 2 m, passagens iniciais ramificadas e piso inferior protegido. Malhas de faces expostas e colisões reconstruídas por pequenos setores, com vizinhos invalidados. Permite remover rocha lateralmente e abrir túneis preservando teto; restante do vale continua como mapa de alturas. Não há preenchimento volumétrico, estabilidade geológica ou streaming global.
- Pincel de escavação e broca removem células; broca acumula progresso dependente de torque/RPM. Fragmentos de rocha opcionais são peças físicas persistentes (72 tipos); quantidade limitada pelo limite global de 180 peças. Reset restaura a mineração anterior.
- Em simulação, personagem/câmera livre pode segurar e soltar peças livres até 30 kg por força limitada (350 N), sem teletransporte. Ainda sem garras e caçambas automatizadas. Teste real no Android pendente.

## Transporte de materiais e lago 1.8.0-dev
- Garra elétrica por canal/sinal, alimentação por cabo ou circuito, retenção por força limitada e reação no corpo da garra. Captura apenas peças livres de estrutura/rocha sem articulação; mandíbulas visuais, não contato mecânico articulado. Alcance, força e carga máxima configuráveis.
- Caçamba aberta com fundo, laterais, traseira e borda frontal de colisão independentes. Carga permanece física, sem inventário. Esteira transportadora acionada por transmissão, com força limitada por torque e repartida entre cargas próximas à superfície. 75 tipos de peças. Lago elíptico com leito e água parada, empuxo e arrasto existentes; sem simulação de inundação.

## Içamento e setores 1.9.0-dev
- Guincho mecânico e gancho (77 tipos). Cabo de comprimento variável por RPM e raio do tambor, força limitada, freio de retenção opcional, retorno de força nos corpos e medição de tensão. Motor positivo recolhe, negativo solta. Cabo é restrição elástica entre pontos, não corda segmentada com colisão ou polias reais.
- Modo experimental opcional de colisões seletivas do terreno durante simulação: vizinhança de câmera, foco, personagem e todas as peças, inclusive previsão curta de deslocamento. Colisões completas em edição; visuais, caverna, mina e elementos do cenário permanecem carregados. Não é streaming integral nem aumento das dimensões do mapa. Diagnóstico de setores ativos.

## Mundo ampliado 2.0.0-dev
- Expansão opcional do vale de 192 × 192 para 384 × 384 m (256 setores de 24 m). Preserva terreno editado, mineração, peças e dano de cenário. Rio estendido e elementos externos determinísticos. Mundos antigos continuam com dimensão original.
- No vale ampliado, malhas e corpos estáticos do terreno são criados/removidos por região. Vizinhança de 5 × 5 setores em torno de câmera/foco e personagem, 3 × 3 ao redor de peças, com anel adicional de retenção e previsão de movimento. Setores descarregados preservam edições. Atualização síncrona a cada 200 ms; ainda pode causar picos em deslocamentos abruptos. Elementos de cenário, rio, mina e caverna continuam carregados; mapa finito e sem LOD distante.
- Corrigido setor totalmente ocupado pela mina, sem geometria de heightfield; validação agora falha explicitamente se detectar erros de script. Diagnóstico mostra setores carregados e habilitados para colisão. Sem benchmark no dispositivo.

## Inundação de terreno 2.1.0-dev
- Opção experimental de água dinâmica no vale: células de superfície de 2 × 2 m, até 2048 células próximas de edições de terreno. Transferência de volume por diferença de nível, respeitando altura do terreno entre células. Rio/lago são reservatórios de nível fixo; valas conectadas recebem água e depressões isoladas não se enchem espontaneamente. Água retida persiste no mundo/reset, com empuxo, arrasto e corrente aproximada. Atualização a cada 250 ms na simulação; malha de água adicional apenas nos setores carregados.
- Não é simulação volumétrica 3D: não inunda a mina/caverna, não calcula ondas, pressão interna, água sobre estruturas ou erosão. Limite de células e desempenho ainda precisam ser avaliados no Android.

## CPU e interface adaptativa 2.2.0-dev
- WorkerThreadPool para cálculos puros de vértices, normais e cores de setores em lotes. Dados de entrada copiados, resultados independentes, publicação protegida por mutex. Malhas, nós e colisões criados apenas na thread principal. Lotes menores que 4 setores usam caminho serial; espera síncrona pelo lote, sem promessa de ausência de travadas. Perfis locais automático/serial/econômico/desempenho; em Android automático até 3 workers, desempenho até 6, em desktop até 8/12, sempre reservando dois processadores lógicos quando disponíveis. Sem afinidade forçada nem física paralela. Diagnóstico de lote e tempo de cálculo.
- Interface inspirada em One UI (não cópia): superfícies arredondadas, contraste, controles de 44 unidades lógicas, margens de 24 unidades mais área segura Android, barra superior rolável e aspect expand para formatos largos. Controles inferiores preservados. Testes reais de recorte, densidade, ergonomia e desempenho ainda pendentes. Android arm64, offline, distribuição privada opcional; nenhum build desktop acrescentado.
- Referências: https://docs.godotengine.org/en/4.8/classes/class_workerthreadpool.html ; https://docs.godotengine.org/en/stable/tutorials/performance/thread_safe_apis.html ; https://developer.samsung.com/one-ui/layout/grid.html ; https://developer.samsung.com/one-ui/layout/basic.html

## Compartilhamento e estabilidade 2.3.0-dev
- Pacote portátil .msl (JSON com tipo, versão, payload e checksum SHA-256) para mundos e montagens. Importação com confirmação, limite 4 MiB, validação estrutural, identificadores/conexões, coordenadas e parâmetros numéricos. Arquivo ou área de transferência (até 512 KiB para copiar). Se o seletor Android não permitir acesso a um local externo, usar texto; SAF/compartilhamento nativo ainda requer teste no aparelho. Checksum detecta corrupção, não autentica autoria. Sem servidor ou conta.
- Salvamentos locais novos por arquivo temporário e rename sem sobrescrever. Importação de montagem preserva configurações e remapeia IDs; rejeita entradas estruturalmente inválidas antes de limpar o mundo. Limite atual de 180 peças mantido.
- Geometria: cache de 169 vértices/cores de grade por setor de 24 m, reutilizados nos triângulos; normais planas preservadas. No vale ampliado árvores/rochas também são instanciadas e removidas com setores, com IDs determinísticos e dano persistente. Conexões visuais em edição só redesenhadas se a geometria mudar. Diagnóstico separa tempo de cálculo/integrar malhas, P95 de quadro, tempo de scripts físicos, memória estática Godot, objetos e draw calls. Não representa PSS/RSS nem todo o tempo do solver físico. Sem benchmark de hardware ainda.

- Complemento da 2.3.0-dev: pré-cálculo assíncrono especulativo de até oito setores por lote e cache de até 32, fora da área carregada. Geração de geometria pura em workers, sem nós; a thread principal não espera tarefas especulativas durante navegação. Setores essenciais mantêm o caminho síncrono de segurança. Escavação invalida cache e resultados obsoletos; saída do mundo aguarda tarefa ativa. Diagnóstico de acertos. Teste real necessário para verificar efeito em FPS, energia e picos de integração.

## Física ambiental 2.4.0-dev
- Desmoronamento opcional na mina: células sólidas sem caminho de faces até a base protegida são removidas em até três por atualização de 250 ms e convertidas em fragmentos físicos ou detritos limitados. É conectividade, não cálculo de tensão, rachaduras ou resistência geológica; não derruba rocha ainda conectada. Reset e salvamento preservam alterações.
- Corda física segmentada como conexão separada da corda elástica e cabo de guincho existentes. Até quatro cordas de 3–12 segmentos de cápsula, juntas de pino, gravidade e colisões com terreno/peças (exceto extremidades e outras cordas). Comprimento inicial com 12% de folga. Distância de 0,5–12 m na criação; segmentos temporários reconstruídos ao iniciar simulação, não persistem individualmente. Não inclui polias de contato nem guincho segmentado.
- Bomba de água ambiental e terminal de captação/descarga (79 tipos). Conecte transmissão à bomba e uma entrada e uma saída aos respectivos terminais. Inundação dinâmica precisa estar ligada. Vazão limitada por rotação, torque, altura e disponibilidade/volume; rio/lago de nível fixo, água armazenada finita. Sem inundação volumétrica subterrânea nem água física dentro das mangueiras. Portas até 50 m da bomba, saída até 5 m do solo. Diagnóstico de vazão e segmentos físicos.

- Biblioteca ampliada com demonstração de bomba ambiental, pêndulo de corda e cenário de benchmark de 100 corpos. Medição de 20 s durante simulação, relatório local copiável (FPS médio, P95/máximo de quadro, tempo de scripts físicos e memória estática, contexto do dispositivo/perfil/cena). Não é resultado de benchmark de aparelho; executar em condições comparáveis. Mantém o limite de 180 peças.

## Água subterrânea 2.5.0-dev
- Opção experimental para a mina volumétrica (12 × 7 × 12 células de 2 m). Água somente nas células vazias, volume máximo de 8 m³ por célula, transferência por gravidade e equalização lateral, conservação de volume entre células e visualização de superfícies. Bombas ambientais transportam água entre mina e rio/lago ou terreno superficial, respeitando capacidade, disponibilidade e altura manométrica. Estado salvo no mundo e no pacote .msl; padrão desligado para mundos anteriores. Não calcula pressão hidrostática ascendente, ondas, infiltração natural, nem a caverna separada; água entra na mina pela bomba. Requer inundação dinâmica ativa.

- Perfis gráficos locais separados do FPS e do perfil CPU: leve (sem chuva visual, sem sombras, copas até 40 m), equilibrado (80 partículas, copas até 80 m), detalhado (160 partículas, sombras direcionais, MSAA 2× e copas até 160 m). Culling de copas não altera colisões ou troncos; não é LOD completo de terreno. Ergonomia local: escala, zona morta radial com remapeamento, opacidade e margem segura dos controles. Benchmark registra perfil gráfico. Testes físicos em celulares pendentes.

## Içamento e cordas 2.6.0-dev
- Guincho com até três polias-guia por rota, conectadas na ordem desejada. Modelo ideal de redirecionamento por centros: comprimento soma dos vãos, forças iguais e opostas por vão, reação nos corpos das guias e ajuste inicial automático. Comprimento também ajustável em Configurar junta / corda. Não calcula contato tangencial, atrito, rotação por contato nem cabo de guincho segmentado; não equivale a um sistema de polias com vantagem mecânica real.
- Corda física configurável: 3–12 segmentos, raio nominal 0,025–0,12 m (limitado pelo comprimento do segmento), massa linear 0,05–0,8 kg/m, comprimento até 18 m quando permitido pela distância inicial, colisão opcional entre segmentos não adjacentes e outras cordas. Configurações persistem nos mundos e montagens. Limite de quatro cordas mantido. Desempenho em Android ainda não medido.

## Renderização e rede 2.7.0-dev
- LOD visual opcional no vale: grade interna de 4 m em setores distantes, bordas originais de 2 m para evitar frestas, malhas completas nas proximidades das máquinas, personagem e foco, em terreno editado, margens de água e estruturas de mina/caverna. Colisão original não muda. Histerese de 12 m, até duas simplificações por atualização de setores; restauração imediata quando necessário. Perfis leve/equilibrado/detalhado com distâncias-base 48/72/120 m. Mantém as malhas completas e armazena malhas visuais simplificadas enquanto os setores estão carregados: reduz triângulos visíveis, não promete reduzir memória ou FPS. Métricas de triângulos e tempo de atualização.
- Cache de topologia de transmissão, sinais, terminais e ramificações. Revalida endpoints/tipo/identidade de cada conexão, sem reconstruir mapas quando só comprimento ou propriedades mudam. Corrige rota ao remover polia-guia. Solver em edição atualizado a 10 Hz; simulação continua a 60 ticks/s. Avisos de bomba sem captação/descarga e guincho incompleto. Sem paralelização adicional do solver e sem benchmark em hardware.

## Construção e conexões 2.8.0-dev
- Gerenciador de conexões individuais: lista por peça, direção, foco no outro componente, edição de juntas/cordas/comprimento de repouso, ordem das polias e remoção sem desconectar o restante. Remoção total com confirmação. Tentativa inválida mantém a origem selecionada.
- Seleção de montagem por conectividade completa ou mecânica, referência preservada; montagem importada já selecionada. Transformação por coordenadas compatível com o vale ampliado, subsolo, rotação relativa ajustável, encaixe da referência na grade e alinhamento por eixo com confirmação. Alinhamento pode alterar a geometria das ligações.
- Validação antes de duplicar/inserir, rejeição de conexões duplicadas e limites de cordas/guias sem substituir a oficina. Não é validação semântica completa de todos os tipos de conexão. Testes físicos de usabilidade pendentes.

## Guincho segmentado variável 2.9.0-dev
- Opção experimental em Configurar junta / corda: cabo de comprimento variável com 3–12 nós esféricos de colisão e vãos elásticos unilaterais, forças iguais e opostas e visualização contínua. Recolhe/libera por RPM e raio do tambor, com limite de 2 m/s, tensão e freio; até dois cabos ativos (24 corpos adicionais). Nós reagem à gravidade e colidem com terreno e outras peças, exceto os extremos. Vãos não têm colisão própria; não é uma corda inextensível, não inclui enrolamento geométrico ou contato tangencial. Rotas guiadas, distâncias iniciais fora de 0,5–12 m e excedentes usam o modelo ideal original, sem duplicar forças. Parâmetros persistem em mundos e .msl; nós são temporários, removidos ao pausar, resetar ou destruir extremidade. Streaming considera suas posições e previsão. Desempenho e estabilidade sob cargas reais pendentes de teste em aparelho.

- Ajuste de estabilidade inicial: rota pendente recalculada antes de criar nós; folga aproximada por busca binária em plano perpendicular ao cabo (excursão inicial limitada a 3 m), raio de colisão limitado pela distância inicial entre nós. Evita excesso artificial de comprimento ao iniciar; não garante ausência de interpenetração com obstáculos.

## Integridade e preparação de testes 2.10.0-dev
- Validação semântica reutiliza as regras de conexão da oficina em registros leves, antes de modificar o mundo. Rejeita conexões incompatíveis, entradas duplicadas e ciclos não suportados; restaura vínculos existentes sem reaplicar o limite geométrico de criação de cordas. Salvamentos incompatíveis são recusados com mensagem, não corrigidos silenciosamente. Recuperação alternada com SHA-256, compatível com slots legados e seleção da última versão válida, gravação antes da simulação quando há alterações. Biblioteca com prévia de peças, conexões, ambiente e tamanho, e bloqueio de arquivos inválidos.
- Roteiro de teste manual em docs/TESTE_ANDROID.md. APK ainda de desenvolvimento; não é release pública nem confirmação de estabilidade em aparelho.

## Chuva e caverna 2.11.0-dev
- Caverna existente agora possui 88 células de 2 × 2 m, piso a 0 m e limite de 3,5 m de coluna por célula. Equalização lateral conservativa, malha de água, empuxo/arrasto pela amostragem existente e transferência pelas bombas entre superfície, mina e caverna. Estado persistente em mundos, recuperação e .msl; exemplo de drenagem disponível. A caverna é um reservatório finito simplificado: sem vazamento pelas saídas, pressão ascendente, erosão ou fluxo por paredes. Não é CFD.
- Acúmulo de chuva opcional, desligado por padrão, com intensidade de jogo acelerada de 0–120 mm/min, independente de partículas e do perfil gráfico. Na chuva, deposita volume somente em células superficiais já registradas fora de fontes fixas, nas células vazias superiores da mina e nas aberturas da caverna. Não cria chuva subterrânea sob rocha nem simula infiltração/evaporação. Diagnóstico registra volume introduzido no passo. Conservação aproximada (limites numéricos e fontes de nível fixo).

- Pipeline de teste: opção de assinatura persistente por três secrets GitHub Actions, sem chave no repositório; fallback debug efêmero identificado. Artefato inclui SHA-256 do APK, fingerprint do certificado e metadados de compilação, e logs de validação em artefato separado. Configuração manual em docs/ASSINATURA_TESTE.md; assinatura persistente não é ativada automaticamente.

## Veículos e instrumentação 2.12.0-dev
- Seis peças novas (85 tipos): suspensão telescópica, manga de eixo, acelerômetro cinemático, sensor de velocidade angular, altímetro e sensor de profundidade de água. Suspensão usa conexão dedicada entre strut e manga (0,25–2,5 m no eixo local −Y), SliderJoint3D com rotação bloqueada e curso por lado 0,05–0,8 m, mola/amortecimento axial e força limitada com reação em ambos os corpos. A roda usa dobradiça separada na manga. Comprimento de repouso, rigidez, amortecimento, força e curso configuráveis; compressão e força inspecionáveis, sinal de compressão normalizado. Não simula geometria de suspensão de braços, pneu deformável, barra estabilizadora ou diferencial de contato.
- Sensores fornecem leitura em unidades físicas e sinal normalizado ajustável para displays, lógica e controladores. Aceleração por diferença de velocidade com filtro (não é acelerômetro de força própria), rotação angular em °/s, altitude relativa ao zero do mundo, profundidade local em água. Novos exemplos: veículo de quatro suspensões e bancada de sensores (12 no total). Persistência/validação dos parâmetros, testes de forças, ciclo de vida das juntas e sinais. Comportamento de condução e custo no Android ainda não medidos.

- Otimização de geometrias repetidas: dentes da engrenagem cônica, rosca sem-fim, broca e cremalheira usam MultiMesh por peça em vez de nós individuais (12–64, 36, 24 e 13 instâncias respectivamente). Mesma geometria/transformações e colisão; pintura agora inclui malhas sob spin e MultiMesh, com materiais independentes por peça. Não equivale a combinar todas as peças do mundo ou a ganho de FPS medido. Correção da escala dos novos sensores na restauração (até 1000).
