# MechanicalSandbox Livre — teste Linux x86-64

Artefato de desenvolvimento (não é distribuição definitiva). Baixe o artefato MechanicalSandbox-CPP-Linux-x86_64 do workflow Aplicação C++ — Linux e Windows, descompacte o ZIP externo e extraia o tar.gz. Mantenha todos os arquivos juntos.

```sh
mkdir -p ~/Jogos/MechanicalSandbox
tar -xzf MechanicalSandbox-CPP-Linux.tar.gz -C ~/Jogos/MechanicalSandbox
cd ~/Jogos/MechanicalSandbox
./MechanicalSandbox-CPP.x86_64
```

Se necessário, use chmod +x no executável. Builds preview incluem run.sh e BUILD.txt. Não é necessário instalar Godot para executar o exportado. O jogo usa OpenGL Compatibility; é preciso driver gráfico funcional. Autoteste sem janela: ./MechanicalSandbox-CPP.x86_64 --headless -- --self-test

Roteiro: testar a oficina inicial, Simular/Pausar, Novo mundo / semente, sobrevivência, inventário, salvar/abrir .msl e .mslr, mapa, conexões LAN com outra instância em user data separado (para não compartilhar arquivos locais), servidor dedicado, e diagnóstico/CSV. Preserve cópia dos saves antes de testar. Em caso de falha, abra pelo terminal e envie log, seed, BUILD.txt, GPU/driver e passos para reproduzir.

Servidor: leia docs/SERVIDOR_LAN.md no repositório. Protocolo 3 requer builds compatíveis. Tráfego não cifrado; LAN confiável ou VPN.

## Controles da prévia 2
WASD move a câmera na garagem, Q/E sobe/desce, Shift acelera, botão central arrasta, direito orbita, roda aproxima/afasta, F foca seleção, Tab recolhe/abre ferramentas. No mundo, I abre inventário, M abre mapa.

A prévia 2 altera também vegetação, material do solo e fauna. Teste fluidez em movimento e estabilidade de FPS; a fauna usa LOD visual por distância.

No mundo, pressione F para capturar o mouse e olhar livremente; Esc libera. Clique esquerdo coleta/ataca e direito interage, E interage, roda muda hotbar. Tab abre ferramentas e libera cursor.

Prévia 3: menu inicial, mundos nomeados, F5 alterna perspectivas. Seed vazia gera número aleatório; texto/número fixa a geração. Mundos nomeados salvam independentemente em user://mundos. Esc libera mouse; pressione de novo para menu. Engrenagens distantes não transmitem movimento.

B abre catálogo; selecione a peça e Adicionar para voltar à mira, clique direito para posicionar/confirmar, esquerdo para prévia, Enter confirma. Clique direito interage/usa item na hotbar. Criação: duplo Space alterna voo, Space sobe, Shift/Ctrl desce. Engrenagens sem contato válido têm ligação vermelha.

O catálogo B agora abre uma grade com categorias e busca, em vez de uma barra extensa. Na sobrevivência, mostra os custos e impede selecionar peças bloqueadas ou sem recursos.
