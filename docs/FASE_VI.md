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
