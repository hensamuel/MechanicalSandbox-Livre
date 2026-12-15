# Roteiro de teste Android — MechanicalSandbox Livre

by HS_Artist • 2.16.0-native-dev • distribuição de teste, não versão estável

## Instalação
- Usar APK arm64 de uma execução aprovada da branch native-core para a versão experimental ou dev para a versão anterior. Conferir compilacao.txt, SHA256SUMS.txt e assinatura.txt. Sem os secrets descritos em ASSINATURA_TESTE.md, o APK debug pode ter assinatura diferente entre runners; antes de desinstalar, exportar mundos/montagens em .msl e copiar para fora do diretório privado do app. Não apagar dados para resolver atualização sem backup.
- Anotar modelo, SoC, RAM, versão do Android, espaço livre e perfil gráfico/CPU. Não coletar identificadores pessoais.
- Testar primeira abertura, modo paisagem, navegação por gestos, recorte/câmera, teclado virtual, retorno do segundo plano e bloqueio de tela. Sem internet deve funcionar.

## Construção e persistência
- Colocar, mover, rotacionar, duplicar, alinhar, selecionar montagem, conectar e desconectar individualmente.
- Salvar duas oficinas, fechar e abrir, verificar prévia da biblioteca e recuperação. Exportar .msl, importar em outro aparelho, comparar peças/conexões e estado do terreno. Tentar importar arquivo truncado: não deve alterar oficina.
- Simular e pausar/resetar; garantir que o estado volta ao snapshot. Verificar recuperação após encerramento do app com alterações pendentes.

## Física e ambiente
- Executar os exemplos de engrenagens, correias, circuito RC, hidráulica, veículo, bombeamento e pêndulo. Verificar duas mãos nos joysticks, botões e retorno ao neutro após perder foco.
- Vale normal e ampliado: percorrer rio, lago, caverna e mina; escavar, desmoronar, carregar/descarregar setores, retornar ao terreno alterado. Bombear água entre rio, superfície, mina e caverna. Executar exemplo de drenagem e ativar chuva acumulável; conferir volume salvo/restaurado e independência da qualidade gráfica. Verificar colisões perto das máquinas.
- Guincho ideal, guiado e segmentado: recolher/liberar carga, pausar, resetar e destruir extremidade; verificar ausência de nós órfãos. Ativar colisão de cordas somente após teste básico.

## Benchmark comparável
- Começar com gráficos equilibrados, CPU automático, limite 60 FPS; mesma cena de 100 corpos, mesma posição de câmera. Executar benchmark de 20 s logo após simular. Repetir três vezes, registrar mediana do FPS e P95. Repetir perfil leve e CPU econômico, mantendo as demais condições.
- Registrar aquecimento perceptível, travamentos, falhas de toque e tempo de abertura. Não inferir temperatura ou consumo a partir do FPS.
- Critérios iniciais: nenhuma perda de salvamento, nenhum crash ou travamento persistente, interface utilizável, física funcional. FPS desejável de pelo menos 30 no perfil leve no aparelho-alvo, não uma garantia.

## Relato
Versão/commit, aparelho, Android, perfil, cena, passos para reproduzir, esperado, ocorrido, relatório de benchmark e captura opcional. Não publicar dados pessoais.

- Veículo suspenso: simular, observar curso e compressão, dirigir sobre os obstáculos, pausar e resetar. Bancada de sensores: verificar leituras em displays e encaminhar sinais a um controlador; testar sensor de água em região inundada.

## Qualidade adaptativa e núcleo
- Teste com a qualidade adaptativa ligada e teto equilibrado, depois detalhado; observe diagnóstico em simulação pesada e após retirar carga. A mudança só afeta os visuais. Desligue para fixar qualidade manual.
- Para A/B controlado, desligue qualidade adaptativa, use mesma cena e câmera, repita três vezes com núcleo ligado/desligado. Compare passos C++, médias por solver, FPS e P95. Não misture o perfil efetivo com o teto manual.
- No vale ampliado, percorra a fronteira de setores, esculpa terreno durante o pré-cálculo e verifique ausência de geometria antiga. Teste água parada, enchimento, drenagem e transição de setores, mantendo os volumes.

## Fase I — 2.19.0-phase1-dev
- Instalar o APK C++ de uma CI aprovada; confira compilacao-cpp.txt, assinatura-cpp.txt e SHA256SUMS-cpp.txt. Sem chave persistente, a atualização pode exigir reinstalação. Exportar backups antes.
- Importar um .msl pelo seletor nativo Android 10+, testar URI de armazenamento interno e um provedor de documentos, cancelar e repetir; exportar cópia e importar novamente. Confirmar original intacto e arquivo local de recuperação.
- Testar retorno ao repouso e inversão de canal; perder foco durante simulação e verificar snapshot de edição.
- Testar cabo segmentado com carga livre, freio, enrolar/desenrolar, pausar/retomar e destruir a ponta. Verificar ausência de nós órfãos. Validar válvula fechada, reservatório pequeno e dois tanques com compressor compartilhado.
- O autoteste headless agora percorre 120 ticks físicos; isso não substitui teste interativo, temperatura, FPS, consumo e compatibilidade de atualização no aparelho.

## Fase III: desempenho e estabilidade
- Em Ajustes, use Diagnóstico e Teste 60 min; simule com oficina real, registre o CSV e encerre manualmente ou após 3600 s ativos. Exportar CSV usa seletor de arquivos. Anote temperatura, RAM e bateria em hardware real; tempos de callbacks não representam GPU isolada.
- Compare 25/50/100/150/180/250 peças, perfis CPU e gráficos, câmera perto/longe, máquinas móveis fora da câmera, chuva, mineração e reinício com `.msl`. Meta 60 FPS (16,67 ms) ou econômico 30 FPS (33,33 ms), não garantia.
- Host: `./build-native/msl_workshop_bench --stress 216000` executa 60 min simulados (sem renderização). CI executa teste curto de 600 ticks e matriz de benchmarks.

- No vale, acione Explorar: HUD separado para caminhada, olhar, pulo, lanterna, corrida e retorno. Verifique que os canais das máquinas não mudam. Teste flutuador inclinado, corrente, vento e asa em movimento; o modelo de forças é aproximado.

## Controles de exploração — incremento 29
No mundo, com as ferramentas recolhidas, use o analógico esquerdo para andar e o direito para mirar. Coletar ataca ou colhe sob a mira; Usar interage, come, planta ou confirma uma peça de construção. Pular duas vezes rapidamente alterna voo na criação; enquanto estiver voando, mantenha Subir ou Descer pressionado. A lanterna continua no painel de exploração. Testar os quatro botões simultaneamente com os analógicos, abrir/fechar catálogo e alternar perspectiva. Verificar que a mira não permanece sobre menus. Esses controles precisam de validação física no Android.

## Incremento 30 — Montagem e perspectivas
- Em criação, ligue duas polias com correia aberta e depois cruzada. Use polia de dobro do diâmetro e confira RPM de metade do valor, invertido na cruzada. Afaste uma polia, incline-a ou desloque-a axialmente: a conexão deve ficar vermelha e a saída parar. Retorne à montagem original, ou remova e refaça a correia para outro vão.
- Corrente: duas rodas dentadas coplanares e mesmo passo. Mude o passo ou afaste uma roda: a transmissão deve parar. Eixo explícito: engrenagem na direção axial de um eixo; deslocamento lateral interrompe a saída.
- Alterne entre primeira pessoa, terceira por trás e terceira frontal. A frontal não exibe mira nem modifica o mundo por Coletar/Usar. Volte a uma perspectiva de interação; tente selecionar peças distantes e confirmar prévia após se afastar.
- Posicione duas engrenagens perto do ponto correto usando grade ativa; a prévia deve ajustar o centro de encaixe (sem mudar significativamente a altura). Confirme e conecte manualmente. Fora da tolerância, não deve atrair peças distantes.

## Incremento 31 — Prévia dinâmica
Escolha Construir, uma peça e mova a mira sobre o solo, outra peça e o céu. A prévia deve seguir a superfície sem criar peças sozinha, ficar vermelha quando sobreposta e desaparecer quando não houver superfície. Teste Usar, Cancelar, abrir/fechar catálogo e mudar perspectiva; em sobrevivência tente confirmar sem material. Verifique performance em montagem com centenas de peças e que recursos são debitados somente ao confirmar.

## Incremento 32 — Fauna

1. Aproxime-se de uma vaca, galinha, ovelha e morador. Confira passada ao andar, curvas, patas em repouso, movimento da cabeça e contato com o personagem. Afaste-se e volte ao setor.
2. Selecione trigo perto de vacas e ovelhas ou sementes perto das galinhas. Em sobrevivência é preciso ter o item. Alimente um par com espaço livre.
3. O filhote começa menor. Salve e reabra após um minuto. Confira o crescimento restante, a indicação de filhote e o bloqueio temporário de coleta de leite, ovos ou lã. Verifique se a troca de perspectiva ou de qualidade não congela as pernas.
