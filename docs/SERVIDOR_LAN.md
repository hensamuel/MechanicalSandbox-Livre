# Servidor próprio (experimental)
Na aba Arquivos, use Hospedar LAN, defina senha com pelo menos 8 caracteres e porta (padrão 47630 TCP/UDP). Convidados usam Entrar por IP ou Procurar LAN. O anfitrião publica a oficina e valida adição, conexão e remoção de peças. Convidados usam Edição remota; não alteram o arquivo local de recuperação.

## Dedicado
Em um PC com o projeto nativo e a extensão compilada, crie um arquivo privado, por exemplo server.json:
```json
{"port":47630,"token":"substitua-por-uma-senha-longa","world":"/caminho/real/oficina.msl"}
```
O mundo deve ser um .msl existente, de criação. Inicie:
```sh
godot --headless --path native_app -- --host-config /caminho/server.json
```
A oficina é salva atomicamente a cada cinco segundos quando modificada. O servidor não simula física enquanto está neste modo de edição. Faça backups independentes.

## Segurança e conectividade
A senha e o tráfego não são criptografados. Use LAN confiável ou VPN privada (por exemplo WireGuard); não exponha esta versão diretamente à Internet. Restrinja permissões do JSON ao usuário do servidor. IP direto funciona quando existe rota entre cliente e host; CGNAT e isolamento de clientes Wi-Fi podem impedir acesso. Descoberta UDP usa broadcast IPv4 e normalmente não atravessa roteadores. Limite inicial: oito conexões, orçamento de mensagens de 8 MiB e snapshots de até 4 MiB antes do envelope de rede. Não há contas centralizadas, matchmaking, sobrevivência cooperativa nem sincronização física em tempo real nesta versão.

## Simulação compartilhada (protocolo 2)
O anfitrião pode executar a física; convidados recebem poses em lotes até 10 Hz e interpolam a visualização, mas não editam durante a simulação. No dedicado, adicione `"simulate": true` ao JSON para executar o mundo carregado. O host grava o estado atual. O cliente ainda é um observador/editor da oficina, não um personagem de sobrevivência independente.

## Protocolo 3 — permissões
Use `observer_token` opcional no JSON do servidor dedicado ou senha de observador na interface. Deve ser diferente da senha de edição e conter ao menos oito caracteres. Observadores recebem o estado e as poses, mas não podem editar. Clientes precisam da mesma versão de protocolo. Ainda não há identidade persistente ou ACL individual.

O núcleo `SurvivalSession` separa atributos e inventários de convidados, mas ainda não está exposto ao protocolo de rede; a versão testável continua limitada à oficina cooperativa.
