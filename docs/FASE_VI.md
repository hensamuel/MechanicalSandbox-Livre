# Fase VI — fundações do sandbox de sobrevivência

## Incremento 1: criação de mundos e segurança de progresso
- Semente numérica 0–2147483647, texto com hash FNV-1a, ou geração aleatória ao deixar vazio. O gerador 1 produz relevo por ruído multiescala, preserva áreas especiais do vale e usa a mesma altura para colisão, malha, recursos e água. A API nativa antiga permanece disponível; formato .msl v7 lê v1–v6 sem mudar relevo legado (gerador 0).
- Novo mundo explícito, com modo escolhido e preservação do anterior em arquivo local identificado por hash. Não é possível alternar diretamente o modo de um mundo vivo inicializado. Salvamento de recuperação periódico também com máquinas em operação na sobrevivência; alcance de construção em 3D.
- Limite geográfico atual permanece 384 × 384 m. Gerador não produz rios novos, nem cavernas distribuídas; essas tarefas dependem de streaming/persistência por região. As fases V–X continuam abertas e distribuição adiada.

## Incremento 2: consistência da sobrevivência
- Estoques separados por mercadoria e preço de compra/venda dependente do estoque, com reposição limitada por comerciante. Migração preguiçosa dos estoques legados.
- Regeneração de árvores/arbustos com tempo e espaço disponíveis. Desgaste de ferramentas em coleta, mineração manual e plantio. Mochila de recuperação após morte (na superfície, mesma coordenada horizontal); sem duplicação na retirada. Novos mundos sobrevivência habilitam desgaste e mochila; mundos antigos mantêm regras anteriores para esses dois recursos. Ferramentas ainda usam durabilidade por tipo, não slots individuais. Interação visual com limite vertical e dano de lobo sem atravessar grandes diferenças de altura.

## Incremento 3: logística e produção industrial
- Armazém, processador mecânico, inventários próprios de brocas e esteiras, rotas de itens (uma saída por equipamento, alcance 12 m), filtros e processamento por trabalho mecânico acumulado. Transferências em etapas de 250 ms, sem duplicação e sem atravessar duas conexões no mesmo passo. Esteiras necessitam de transmissão ativa; armazém e conexão direta são passivos. Processador usa as receitas existentes e insumos reais; aproximação de energia do solver mecânico, não balanço termodinâmico. Brocas bloqueiam a mineração volumétrica se o estoque estiver cheio e não enviam minério diretamente ao jogador.
- Interface de estoque, depósito/retirada e configuração pelo seletor de receitas. Persistência de entradas, saídas e energia de processamento. Catálogo: 116. Ainda não há objetos visíveis de itens nas esteiras nem inventário de slots completo.

## Incremento 4: mundo procedural maior
- Tamanho configurável: 384, 768 ou 1.536 metros por lado, até 4.096 chunks de 24 m (16 vezes a área anterior). A malha passa a usar somente 169 amostras por chunk e mapa esparso de edições, sem alocar a altura do mapa inteiro. O streaming físico/visual e a água utilizam a extensão escolhida. IDs naturais reservam a faixa central legada e uma faixa independente externa; vilas adicionais são determinadas pela semente. Sorteio de recursos de mundos procedurais usa diretamente mt19937 para evitar depender de uniform_real_distribution entre plataformas. Arquivos v8 preservam extensão; legados continuam limitados à extensão anterior. A geração é sob demanda dentro da fronteira, ainda não infinita; o save continua monolítico e as cavernas volumétricas localizadas.

## Correção de integração e compatibilidade
- Geração aleatória trata falhas de entropia no núcleo C++ (a ponte Godot é compilada sem exceções em Linux/Android). Backup de mundo anterior visível na biblioteca de oficinas. Validação de entidades e setores na extensão escolhida, interrupção da coleta de células hídricas após orçamento, teste de roundtrip do mundo ampliado, estoque industrial e desgaste na aplicação.

## Incremento 5: construção, jogador e pecuária
- Dez peças civis com colisões compostas onde necessário: paredes de madeira/pedra/tijolo, piso, telhado, porta, janela, viga de aço, escada e cerca. Custos específicos usam vidro, tijolo e aço em vez do custo genérico; folhas de porta ainda precisam de montagem/junta para abertura. Catálogo: 126.
- Sete itens novos (ovo, leite, lã, couro, carne assada, espada, armadura), três receitas, coleta renovável de produtos animais, espada equipável e armadura com redução de dano de criaturas. Ataque com intervalo e proteção de animal domesticado. Inventário agora 28 tipos; v9 lê 15/21 tipos de arquivos anteriores e estoques industriais de 21. Hotbar de 8 atalhos reconfiguráveis com seleção por toque/teclas 1–8, barras de estado e coordenadas. A hotbar é uma referência ao inventário agregado, não inventário de slots com pilhas independentes.

## Incremento 6: progressão e ecossistema
- Pesquisa em cinco eras com custos explícitos; estações de fabricação e forno exigidos para receitas selecionadas quando a regra está ativa. Dois componentes civis novos. Novos mundos sobrevivência habilitam a progressão, mundos antigos preservam regras existentes. Estatísticas de coleta, produção, exploração e combate, e tela de pesquisa.
- Ruínas com saque único, javalis e criaturas noturnas geradas deterministicamente nos setores, com retorno após intervalo e distância segura. Moradores têm profissão determinística e reposição especializada. Regeneração usa consulta espacial e movimento tenta desvio simples de obstáculos. Não é navegação por malha nem IA completa. .msl v10; catálogo 128.

## Incremento 7: energia renovável e recarga
- Painel solar (hora, nuvens, área e orientação), gerador eólico (vento, área e eficiência), carregador e saída CC-CC com reserva finita. O carregador recebe energia por circuito e transfere apenas a energia útil após perdas; a saída consome sua reserva, sem gastar energia recebida no mesmo tick. Fontes renováveis possuem orçamento por tick, sem armazenamento implícito. Baterias novas em sobrevivência tecnológica começam vazias. Quatro peças; 132 no catálogo. Conversor em dois módulos por limitação atual dos terminais, ainda não é inversor CA nem modelo de chaveamento de alta frequência.

- Correção da serialização do mundo: payload JSON utiliza precisão completa dos números; teste de relevo verifica tolerância de 1e-12 e registra o diagnóstico de leitura em caso de falha.

## Incremento 8: transporte e jogador
- Banco de comando permite montar/desmontar, acompanha o corpo físico, usa canais 1 e 2 para aceleração/direção e restaura canais ao sair. Terceira pessoa com câmera que evita obstáculos, avatar simples com movimento de membros, caminhada agachada (sem mudar cápsula). O banco não é um veículo pronto: deve ser ligado fisicamente à montagem criada pelo jogador.
- Trilho e eixo ferroviário com geometria e orientação de movimento, consulta espacial de segmentos próximos, forças limitadas de guia e tração baseada em RPM/torque. Não há ainda sistema de itinerários, cruzamentos ou sinalização ferroviária. Catálogo 135. Recursos gráficos/controle aguardam teste interativo.

## Incremento 9: cavernas regionais
- Cavernas sem depender da mina central, determinadas por semente e setor, com rampa, câmara coberta, paredes, teto, piso e depósitos internos escaváveis manualmente ou por brocas. A malha usa o mesmo streaming do terreno, sem abrir buracos no LOD. Limites externos e rocha de sustentação preservados. Edições subterrâneas próprias em .msl v11, retomada do jogador abaixo da superfície quando dentro de caverna. Novos mundos ativam o recurso; antigos mantêm topografia. A geometria é de câmaras locais, não um sistema ilimitado de túneis interligados; água regional não desce pela entrada nesta revisão.
- Busca do catálogo atualizada para incluir tanto bateria quanto carregador, sem enfraquecer teste de correspondência.

## Incremento 10: clima, desgaste e escalabilidade
- Perfil climático versionado com campos contínuos de temperatura/umidade, sete biomas, distribuição de recursos e cor do terreno diferenciadas. Estações, vento e precipitação determinados pela semente e idade; neve visual em frio, temperatura do jogador e dano térmico opcional, efeito sazonal em plantas. Não altera o relevo dos mundos antigos. Formato v12.
- Desgaste de máquinas por operação/carga, reparo consumindo material; gamerules próprias. Índice espacial de carga dinâmica em grippers/esteiras, cache de portas hidráulicas de bombas d'água por passo e seleção rotativa de brocas com orçamento adaptativo, evitando que somente as primeiras brocas funcionem. Desempenho adaptativo durante exploração, estimativa de memória de entidades corrigida. Ainda há scans globais do mundo e não há ECS completo.

### Incremento 11 — Navegação
- Mapa de setores conhecidos, zoom local, posição, retorno e marcadores nomeados. Seleção de destino com direção cardinal e distância. Limite de 128 marcadores por mundo; persistência no modelo v13 com leitura das versões anteriores.

## Incremento 12 — Oficina cooperativa LAN (experimental)
Servidor TCP autoritativo, descoberta UDP, conexão direta, senha de sessão, protocolo versionado, limite de oito conexões, mensagens limitadas e operações add/connect/remove validadas. Convidados visualizam cópia da oficina, sem gravá-la como recuperação local; anfitrião publica estado ao aceitar edição ou por comando. Somente criação pausada. Porta padrão 47630 TCP/UDP. Sem criptografia: usar rede confiável ou VPN, não expor diretamente à Internet. Ainda não é multiplayer de sobrevivência nem sincronização de física em tempo real. Permissão INTERNET no APK nativo.

## Incremento 13 — Corrente alternada experimental
Inversor CA de reserva finita recarregável, tensão bipolar senoidal e retificador CA-CC que entrega energia por porta de recarga. Solver nodal passa a limitar a energia de fontes com EMF negativa. Os dois componentes são exclusivos dos terminais nodais (não aceitam atalhos de fio direcional). Frequência didática até 5 Hz para resolução temporal atual, não representa rede 50/60 Hz ou eletrônica de chaveamento. Catálogo 137. Teste de polaridade e balanço energético.

## Incremento 14 — Interfaces e servidor próprio
Inventário em grade de 28 tipos de item, seleção e ações de consumo/equipamento/atalho; inventário continua agregado no núcleo, sem limite de pilhas físicas. Editor visual sequencial de blocos RPN com entradas, constantes e operações, validação antes de aplicar. Servidor dedicado usa o mesmo executável Godot em modo headless, com arquivo JSON local e salvamento atômico a cada 5 segundos quando há mudanças. Somente oficina criativa pausada. Não requer infraestrutura central.

## Incremento 15 — Estruturas, ferrovias e áudio
- Cargas gravitacionais e momento aproximado transmitidos por uma floresta de soldas a apoios fixados. Soldas frágeis com limite em N podem romper por sobrecarga, com redução por desgaste. Gamerule optativa; não substitui análise por elementos finitos nem distribui cargas por múltiplos apoios de modo exato. Campo break_force persistido no modelo v14.
- Sensor de ocupação ferroviária com sinal normalizado, comando de habilitação de segmentos por automação. Permite construir intertravamentos e desviar em bifurcações via sinais; não é roteador automático. Catálogo 138.
- Sons procedurais originais: hum de máquina conforme RPM/carga, impactos espaciais, limite de vozes próximas (4 mobile/8 PC), opção de desligar áudio.

## Incremento 16 — Física compartilhada
Protocolo 2: snapshots em alterações de topologia/edição, poses em lotes de até 4096 peças a 10 Hz com descarte quando há fila de envio, interpolação no convidado e simulação no servidor dedicado por opção. Teste de loopback TCP no smoke test (autenticação, snapshot e edição). Não é lockstep; somente host calcula física. Sobrevivência multiplayer permanece pendente.

## Incremento 17 — Hidráulica e navegação local
Motor hidráulico com retorno obrigatório ao reservatório de origem, cilindrada configurável, torque proporcional a pressão e RPM à vazão. Reserva uma fração da vazão da bomba junto aos atuadores, retorno sem perda líquida de óleo e perdas aproximadas de linha. Catálogo 139; modelo v15. Não é simulação de duas câmaras independentes nem inclui acumulador hidráulico. Navegação local A* de moradores, lobos domesticados e inimigos com objetivo, cache temporário e orçamento de oito buscas por passo de entidades; evita água, declives e obstáculos conhecidos. Não há navmesh global nem navegação em construções de múltiplos pisos.

## Incremento 18 — Persistência regional e pacotes de peças
Formato opcional .mslr: manifesto com SHA-256, regiões de 96 m, arquivos imutáveis por hash para entidades, setores gerados, alterações de terreno e inundação. Reutiliza regiões idênticas e publica manifesto por último; preserva .msl e backup. A leitura ainda reconstrói o estado completo em memória e mantém peças/conexões no manifesto. É uma base para streaming de saves, não mundo infinito. Pacotes JSON declarativos de presets de peças existentes, importação explícita, validação pelo codec e inserção na oficina criativa. Sem execução de código de terceiros, sem ABI de plugins nativos. 

## Incremento 19 — Prévia Linux e roteamento ferroviário
- Protocolo 3 com credenciais separadas para edição e observação; autorização no servidor, campos de senha mascarados e teste loopback de observador.
- Roteamento por Dijkstra entre pontas de trilhos ancorados, respeitando distância e ângulo entre segmentos; seleção visual dos trechos de uma rota. Não controla trens automaticamente nem reserva vias.
- Versão 3.0.0-linux-preview.1, exportação Linux x86-64 com instruções, launcher, identificação do commit e checksum do executável. Distribuição final permanece adiada.

## Incremento 20 — Estado independente de jogadores (núcleo)
SurvivalSession separa inventário, equipamento, atributos, posição e progresso por jogador, usando operações autoritativas sobre entidades compartilhadas. Colheita, fabricação, consumo, comércio, baús, plantio e pesquisa executam no contexto do jogador; teste garante que um recurso só possa ser coletado uma vez e o inventário do anfitrião não seja alterado. Movimento terrestre preliminar validado no servidor com orçamento de tempo, sem teleportes de cliente. Esta classe ainda não está conectada ao transporte LAN nem ao salvamento de perfis, e não representa sobrevivência cooperativa jogável.

## Incremento 21 — Experiência de edição e interface
Câmera de garagem com WASD, Q/E, Shift, arraste central, F para focar e translação de dois dedos. Interface compacta 1280×720, ferramentas recolhíveis por Tab, categorias com botões em múltiplas linhas e rolagem vertical, ações contextuais de seleção e exploração. I/M para inventário/mapa. Prévia Linux 2.

## Incremento 22 — Mundo visual e fauna
Vegetação com copas arredondadas, troncos cônicos, arbustos e pedras orgânicas; gramíneas determinísticas por setor em instancing com movimento de vento e densidade por qualidade. Material natural sem padrão quadriculado dos cubos e detalhe sutil do solo. Fauna próxima e NPCs usam modelos procedurais articulados distintos (vaca, ovelha, galinha, lobo, javali, humanoide), interpolação de posição e direção a cada quadro, passada e cabeça animadas. Fauna distante mantém representação simplificada instanciada. Limite visual de 16 rigs móveis/36 desktop, sem limite de entidades do mundo introduzido. São modelos estilizados procedurais, não assets de produção com esqueleto, texturas PBR ou animações capturadas. A geometria física anterior é preservada.

## Incremento 23 — Ambientação e controle de exploração
Céu procedural com horizonte e iluminação por hora/clima, névoa de distância, maior densidade de gramíneas em campos/florestas/áreas úmidas. Modo de mouse capturado opcional no PC, mira central, clique esquerdo coleta/ataca, direito interage, E interage, rolagem alterna hotbar, F alterna captura, Esc libera. Diálogos liberam cursor e a bandeja inicia recolhida ao entrar em mundo.

## Incremento 24 — Contato de engrenagens e câmera
Engrenagens paralelas só transmitem torque/RPM quando os dentes têm módulo compatível, distância radial de engrenamento, sobreposição axial e eixos alinhados. Ligações antigas permanecem no save, mas ficam inativas quando separadas. Relação de transmissão por número de dentes; carga desconectada não é repassada. Exemplo inicial corrigido. Modelo analítico de contato, não simulação individual de dentes. F5 alterna primeira pessoa, terceira por trás e terceira frontal; câmera evita atravessar obstáculos. Correção de API de céu e passo de animais baseado no deslocamento de alvo.

## Incremento 25 — Menu e mundos nomeados
Menu inicial com um jogador, multijogador e configurações, lista de mundos em user://mundos, criação com nome, modo e semente opcional, salvamento por arquivo independente. Mundo novo sempre usa gerador 1, clima e cavernas regionais; mina inicial gerada igualmente nos dois modos. Limite atual 1536 m de largura. Criação e sobrevivência começam em exploração. Arquivos .msl anteriores podem ser abertos manualmente. Menu de rede ainda utiliza oficina cooperativa, não sobrevivência remota.

## Incremento 26 — Interação direta e construção no mundo
Mira de interação calculada a partir do jogador nas três perspectivas, checagem de oclusão e alcance, comandos enfileirados para o passo físico. Botão direito usa alimento/semente, alimenta/domestica animais conforme hotbar, coleta produtos, interage ou seleciona máquinas; esquerdo coleta/ataca. B abre catálogo, clique direito confirma colocação válida, Enter confirma prévia. Voo criativo por duplo espaço, Space sobe, Shift/Ctrl desce. Melhorias na interpolação de criaturas, pé acompanha terreno, animação suaviza início/fim de passada. Engrenagens com colisor de núcleo (não discos exteriores sobrepostos), prévia permite contato válido de dentes, linhas de engrenagem inválida vermelhas. Teste de semente entre modos e ordens de geração. Salvamento independente com proteção ao importar ou recuperar outro mundo.

## Incremento 27 — Catálogo de construção e HUD contextual
Catálogo em grade aberto por B/Construir, com busca e categorias, acesso direto à colocação, requisitos tecnológicos e custos exibidos na sobrevivência. Hotbar de consumíveis fica no modo sobrevivência; botão de voo só na criação. Informação sob a mira identifica recurso/animal/peça e vida de criaturas. Teste automatizado de construção do menu e catálogo. 

## Incremento 28 — Comportamento e reprodução da fauna
Animais feridos se afastam do jogador; criaturas móveis próximas recebem separação suave, e o movimento evita entradas de cavernas também nas rotas de desvio. Reprodução distingue alimentação ativa de recuperação, busca parceiro mais próximo e só cria um filhote em posição livre, em solo seco e sem declive abrupto. Filhotes começam com vida cheia e não podem reproduzir imediatamente. Reutiliza o campo growth apenas para o estado de alimentação de animais; o formato de save não muda. Testes de regressão cobrem sobreposição, consumo, cooldown e gamerule. A separação é comportamental, não colisão física rígida entre animais; validação visual ainda necessária.

## Incremento 29 — Interação direta no toque
HUD de exploração usa os quatro botões Pular, Coletar, Correr e Usar; ações de coleta e uso passam pelo mesmo caminho da mira e do passo físico do PC. Mira central e informação contextual visíveis com ferramentas recolhidas. Duplo toque em Pular alterna voo criativo; botões passam a Subir/Descer, mantendo movimento vertical enquanto pressionados. Lanterna permanece no painel. Ovos também podem ser consumidos pela ação de uso. Interface de toque deixa de exibir porcentagens nos botões de ação. A validação em aparelho permanece pendente.

## Incremento 30 — Transmissões montadas e alcance de interação
Correia aberta/cruzada requer duas polias coplanares, e corrente requer duas rodas dentadas com passo compatível. O vão é medido ao criar a ligação e preservado no campo existente length; afastamento, desalinhamento e interseção suspendem RPM, torque e propagação de carga. A relação das polias usa raio efetivo da superfície do canal, não o parâmetro de dentes. A corrente usa dentes, com inversão de sinal para eixos locais opostos; engrenagens também respeitam o sentido do eixo local. Eixo explícito entre componentes axiais passivos exige coaxialidade e alcance longitudinal. Ligações internas/legadas, incluindo motor ligado diretamente a outros componentes, continuam abstratas; não há novo modelo de rotor físico, tensionador elástico ou colisão de elos. O overlay mostra as duas tangentes de correias/correntes montadas, vermelho quando desconectadas, e avisa no ato de conectar. Saves antigos são preservados; se um vão antigo não corresponder à montagem, recrie a ligação.
Na terceira pessoa frontal, a mira e as ações diretas são suspensas (modo de visualização). Câmera por trás e primeira pessoa mantêm interação a partir dos olhos; seleção por raio e construção têm alcance limitado, e uma prévia fora de alcance é descartada. Ações pela mira não buscam automaticamente outra entidade. Testes de regressão cobrem relação de raios, sentido, separação, desalinhamento, passo e carga.
A prévia de engrenagem com grade ativa também procura um encaixe de dentes próximo, preservando altura e rejeitando módulos incompatíveis; o ajuste é limitado a 30 cm e não cria a ligação sozinho.

## Incremento 31 — Construção direta com prévia dinâmica
Com a mira ativa e uma peça selecionada, a prévia acompanha a superfície aproximadamente oito vezes por segundo, sem construir nem modificar o terreno até confirmar. A mensagem contextual indica ausência de superfície, sobreposição ou recursos/tecnologia insuficientes; Usar/clique direito e Enter recalculam a prévia antes de confirmar. O botão Cancelar aparece enquanto há construção/conexão/ferramenta ativa; Esc cancela antes de liberar o cursor. Ações duplicadas Coletar/Interagir foram retiradas da barra rápida mobile (permanecem no HUD). A verificação de sobreposição usa limites locais já armazenados pela representação visual e rejeição conservadora por esfera antes de calcular o AABB, evitando reconstrução de cache de geometria e buscas lineares repetidas de peças a cada prévia. Ainda é teste aproximado de AABB e percorre as peças existentes; não substitui índice espacial ou colisão exata.

## Incremento 32 — Fauna, movimento e crescimento

Modelos originais por perfis elípticos, com cor por vértice e uma malha compartilhada por espécie e articulação. O passo acompanha o deslocamento horizontal interpolado entre amostras de IA. Há flexão de joelhos, cauda, asas de galinha e movimentos de repouso. As criaturas próximas usam cápsulas para contato com o explorador e seleção. A simulação de máquinas continua independente dessas cápsulas. A navegação distingue a largura dos obstáculos e tenta sair de posições sobrepostas. O rebanho acompanha trigo ou sementes conforme a espécie e a seleção da barra rápida.

Filhotes crescem durante 120 segundos de simulação e só produzem recursos e se reproduzem como adultos. A duração restante é opcional no registro da entidade. O modelo de arquivo passa para v16 e continua lendo v1–v15. Ao testar uma compilação antiga, use uma cópia anterior do mundo. A representação distante ainda é simplificada. O tipo de colisão é uma aproximação do corpo, sem contato de cada membro nem simulação de massa.
