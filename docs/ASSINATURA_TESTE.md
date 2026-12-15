# Assinatura persistente de APK de teste

by HS_Artist — distribuição privada de desenvolvimento.

Sem configuração, o workflow mantém a assinatura debug efêmera. APKs de runners diferentes podem não atualizar a instalação anterior. A chave de teste persistente é opcional e **não** é a chave de uma eventual release pública. Não envie a chave ou senha por chat, nem inclua no repositório, em logs ou em artefatos.

## Preparação local

Em um PC com JDK, execute fora do repositório:

```sh
keytool -genkeypair -keystore msl-teste.p12 -storetype PKCS12 \
  -alias mslteste -keyalg RSA -keysize 2048 -validity 10000 \
  -dname "CN=MechanicalSandbox Teste"
```

Use uma senha forte, mantenha cópia privada segura e não perca a chave. O formato PKCS12 utiliza a mesma senha para o armazenamento e a chave neste fluxo.

No GitHub, em Settings → Secrets and variables → Actions, configure os três secrets do repositório:

- `ANDROID_TEST_KEYSTORE_B64`: conteúdo base64 do arquivo PKCS12 (gerado localmente por `base64 -w0 msl-teste.p12`, sem publicar ou enviar a saída a terceiros).
- `ANDROID_TEST_KEYSTORE_PASSWORD`: senha da chave/armazenamento.
- `ANDROID_TEST_KEY_ALIAS`: `mslteste` (ou o alias escolhido).

Todos os três são exigidos se algum estiver presente. O runner decodifica a chave em arquivo temporário com permissões restritas, valida o alias, exporta e remove o arquivo temporário. Não use a chave pública de produção para builds de desenvolvimento.

## Verificação e atualização

Cada artefato inclui o APK, SHA256SUMS.txt, assinatura.txt e compilacao.txt. Compare o fingerprint SHA-256 do certificado com o build anterior. No Linux, dentro da pasta descompactada:

```sh
sha256sum -c SHA256SUMS.txt
adb install -r MechanicalSandbox-Livre.apk
```

A assinatura deve ser a mesma e o versionCode não pode diminuir. O primeiro build assinado com a nova chave não substitui uma instalação com assinatura diferente: exporte e verifique os mundos .msl fora do aplicativo antes de desinstalar. Nunca use a desinstalação como correção automática.

Se a chave persistente for perdida, os APKs assinados com outra chave não poderão atualizar as instalações anteriores. O pipeline permanece em exportação debug, offline e arm64; não há publicação pública nem distribuição automática.
