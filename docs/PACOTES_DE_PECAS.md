# Pacotes declarativos de peças (v1)
Importe um JSON na aba Arquivos > Importar pacote de peças. Depois selecione um preset no seletor da oficina e use Usar preset. O preset reaproveita uma peça base existente e os parâmetros são validados pelo núcleo. Disponível em criação; ao salvar a oficina, a peça é independente do arquivo de pacote.

```json
{"format":"MechanicalSandbox-PartPack","version":1,"presets":[{"name":"Flange de aço","kind":"custom_block","dimensions":[1.2,0.2,1.2],"mass":3,"bore":0.4,"finish_color":"#8a919a"}]}
```

Campos aceitos: nome, dimensões, massa, escala, abertura, acabamento, atrito, elasticidade, rugosidade, metallic, dentes, relação, parâmetros da engrenagem, torque, RPM, eficiência, programa RPN e durabilidade, usando as chaves do exemplo e as propriedades do .msl. Não é possível adicionar solvers nem executar código nativo por este formato.
