# Segurança

## Como relatar uma falha

**Não abra uma issue pública.** Use um
[aviso de segurança privado](https://github.com/hernique33comiitei/saldo/security/advisories/new)
no GitHub, com:

- o que acontece e como reproduzir (de preferência com `saldo --demo`);
- a versão (`saldo --version`) e o sistema (distribuição ou versão do Android);
- o impacto que você vê.

Nunca mande o seu Client ID, Client Secret, IDs de item ou dados reais das suas contas.

O Saldo é mantido por uma pessoa só: a resposta vem assim que possível. Correções saem numa nova
versão, e o aviso é publicado depois que ela estiver disponível.

## Versões cobertas

Só a [última versão](https://github.com/hernique33comiitei/saldo/releases/latest) recebe correções.

## O que o Saldo protege

- **Credenciais da Pluggy** (Client ID e Secret): só no chaveiro do sistema (Secret Service /
  KWallet, pelo `secret-tool`) ou no Android Keystore. Nunca em arquivos, configurações ou logs.
- **Chave de API da Pluggy:** só na memória, renovada a cada 2 horas.
- **Dados financeiros:** só no cache local (`~/.local/share/saldo/`, pasta 0700 e banco 0600; no
  Android, a pasta privada do app).
- **Rede:** só `https://api.pluggy.ai`. Sem telemetria, sem outros servidores.

Falhas nesses pontos (credenciais ou dados que vazam para arquivos, logs, outros apps ou outros
servidores) são as mais importantes de relatar.
