<p align="center">
  <img src="data/icons/saldo.svg" width="128" alt="Ícone do Saldo" />
</p>
<h1 align="center">Saldo</h1>
<p align="center">
  <a href="https://github.com/hernique33comiitei/saldo/releases/latest"><img src="https://img.shields.io/github/v/release/hernique33comiitei/saldo?sort=semver&label=vers%C3%A3o" alt="Versão" /></a>
  <a href="https://github.com/hernique33comiitei/saldo/releases"><img src="https://img.shields.io/github/downloads/hernique33comiitei/saldo/total?label=downloads" alt="Downloads" /></a>
  <a href="https://github.com/hernique33comiitei/saldo/actions/workflows/ci.yml?query=branch%3Amain"><img src="https://github.com/hernique33comiitei/saldo/actions/workflows/ci.yml/badge.svg?branch=main&amp;event=push" alt="CI" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licen%C3%A7a-MIT-blue.svg" alt="Licença MIT" /></a>
  <br />
  <img src="https://img.shields.io/badge/Fedora-42%20%7C%2043%20%7C%2044%2B-51A2DA?logo=fedora&amp;logoColor=white" alt="Fedora 42, 43 e 44 ou mais novo" />
  <img src="https://img.shields.io/badge/Debian-13%2B-A81D33?logo=debian&amp;logoColor=white" alt="Debian 13 ou mais novo" />
  <img src="https://img.shields.io/badge/Ubuntu-26.04%2B-E95420?logo=ubuntu&amp;logoColor=white" alt="Ubuntu 26.04 ou mais novo" />
  <img src="https://img.shields.io/badge/Android-9%2B-3DDC84?logo=android&amp;logoColor=white" alt="Android 9 ou mais novo" />
  <img src="https://img.shields.io/badge/KDE%20Plasma-6-1D99F3?logo=kde&amp;logoColor=white" alt="KDE Plasma 6" />
  <br />
  <a href="#instalação">Baixar</a> · <a href="#conectar-o-meu-pluggy">Guia do Meu Pluggy</a> · <a href="#onde-roda">Onde roda</a> · <a href="https://github.com/hernique33comiitei/saldo/issues/new/choose">Relatar um problema</a> · <a href="https://github.com/hernique33comiitei/saldo/releases">Novidades</a>
</p>

<h3 align="center">Todos os seus bancos num só lugar. Seus dados só no seu aparelho.</h3>

<p align="center">
Suas finanças são assunto seu. O Saldo junta as contas, os cartões de crédito e os investimentos dos
seus bancos pelo <strong>Open Finance Brasil</strong>, sem servidor, sem cadastro e sem anúncio. As
credenciais ficam no chaveiro do sistema, os dados só no seu aparelho, e a única conexão é com a
Pluggy. Feito para o KDE Plasma e para o Android.
</p>

## Instalação

Baixe o arquivo do seu sistema na
[página da última versão](https://github.com/hernique33comiitei/saldo/releases/latest):

| Sistema                                     | Arquivo                               | Para instalar                                     |
| ------------------------------------------- | ------------------------------------- | ------------------------------------------------- |
| Fedora 42, 43 ou 44 (o `fc44` serve no 45+) | `saldo-<versão>-1.fc44.x86_64.rpm`    | `sudo dnf install ./saldo-*.fc44.x86_64.rpm`      |
| Debian 13 ou testing                        | `saldo_<versão>-1-debian13_amd64.deb` | `sudo apt install ./saldo_*-debian13_amd64.deb`   |
| Ubuntu 26.04, 26.10 ou derivados (Kubuntu)  | `saldo_<versão>-1-ubuntu26.04_amd64.deb` | `sudo apt install ./saldo_*-ubuntu26.04_amd64.deb` |
| Android 9 ou mais novo                      | `saldo-<versão>-arm64-v8a.apk`        | abra o arquivo no celular                         |

No Fedora, troque `fc44` pela sua versão (`cat /etc/fedora-release`). No Android, o sistema pede uma
vez para permitir instalar apps pelo navegador. Na primeira vez, o Saldo abre um guia para
[conectar o Meu Pluggy](#conectar-o-meu-pluggy). Para conhecer o app sem conta: `saldo --demo`.

<p align="center">
  <img src="data/screenshots/overview.png" width="800" alt="Visão geral do Saldo no computador" />
</p>

| No celular                                                       |                                                                  |                                                           |
| ---------------------------------------------------------------- | ---------------------------------------------------------------- | --------------------------------------------------------- |
| ![Visão geral no Android](data/screenshots/android-overview.png) | ![Extrato no Android](data/screenshots/android-transactions.png) | ![Cartões no Android](data/screenshots/android-cards.png) |

| No computador                                     |                                                  |                                                  |
| ------------------------------------------------- | ------------------------------------------------ | ------------------------------------------------ |
| ![Cartões de crédito](data/screenshots/cards.png) | ![Transações](data/screenshots/transactions.png) | ![Widget do Plasma](data/screenshots/widget.png) |

## Recursos

- **Visão geral do mês:** dinheiro nas contas, entradas e saídas, gastos por categoria, entradas e
  saídas mês a mês e a evolução do saldo.
- **Cartões de crédito:** limite geral e de cada cartão, fatura aberta, última fatura (quantos dias
  faltam para vencer e quanto mudou em relação à anterior), próximas faturas e as parcelas que ainda
  vão chegar, mês a mês. Um gráfico mostra as últimas faturas e a aberta; tocar numa barra abre os
  lançamentos daquela fatura. Cartões que dividem o mesmo limite contam uma vez só.
- **Extrato** com busca e filtros por mês, conta e categoria.
- **Totais que fecham:** transferências entre as suas próprias contas e pagamentos de fatura ficam
  fora de entradas e saídas, e um estorno abate as despesas. Se o Saldo errar, dá para marcar à mão
  se um lançamento é entre as suas contas ou não.
- **Investimentos**, com rendimento.
- **Seus dados em planilha:** *Configurações → Dados locais → Exportar…* salva tudo o que a Pluggy
  mandou num `.zip`, com uma tabela CSV para cada tipo de dado (contas, lançamentos, faturas,
  investimentos…).
- **Widget do Plasma 6:** saldo e limite direto no painel; o clique do meio esconde os valores.
- **Android:** abas embaixo, puxar para atualizar, tema claro ou escuro.
- **Português e inglês**, tema claro ou escuro, no computador e no celular.

## Privacidade e limites

- **Sem servidor e sem cadastro.** O app conversa direto com `https://api.pluggy.ai`, e nada mais:
  não há telemetria, anúncio nem conta no Saldo.
- **Credenciais no chaveiro:** Client ID e Secret ficam no chaveiro do sistema (Secret Service /
  KWallet) ou no Android Keystore, nunca em arquivos. A chave de acesso da Pluggy fica só na memória.
- **Dados só no aparelho:** cache em `~/.local/share/saldo/` (pasta 0700, banco 0600), preferências
  em `~/.config/saldorc`.
- **Só bancos brasileiros**, pelo Open Finance Brasil, com o Meu Pluggy como intermediário.
- **Até 5 bancos:** o Meu Pluggy conecta um banco por autorização, e no máximo 5.
- **Uma atualização por dia:** o Meu Pluggy atualiza os bancos sozinho, uma vez por dia, e isso não
  pode ser forçado; o *Atualizar* relê o que a Pluggy já tem. Se um banco demora a mandar algo (há
  cartões que só mandam as compras dias depois), o Saldo mostra assim que a Pluggy tiver.
- **Autorizações duram um ano.** O Saldo avisa 30 dias antes; renovar pode mudar o ID do item.

## Onde roda

Cada [release](https://github.com/hernique33comiitei/saldo/releases/latest) traz o app para
**Android** (`.apk`, arm64), e o app com o widget do Plasma para **Fedora** (um `.rpm` por versão) e
**Debian / Ubuntu** (um `.deb` para cada), em x86_64. Antes de publicar, cada pacote é instalado e
aberto numa instalação limpa de cada versão das tabelas abaixo. Debian 12, Ubuntu 24.04 e anteriores
não têm o KDE Frameworks 6, que o Saldo usa.

<details>
<summary>Versões testadas de cada sistema</summary>

### Android (APK)

| Versão do Android      | Saldo 0.0.x | Saldo 0.1.x | Saldo 0.2.x |
| ---------------------- | :---------: | :---------: | :---------: |
| Android 8 ou anterior  |     ❌      |     ❌      |     ❌      |
| Android 9 ou mais novo |     ✅      |     ✅      |     ✅      |

Só o app: o widget é do Plasma (desktop).

### Fedora (RPM)

| Distribuição          | Saldo 0.0.x | Saldo 0.1.x | Saldo 0.2.x |
| --------------------- | :---------: | :---------: | :---------: |
| Fedora 41 ou anterior |     ❌      |     ❌      |     ❌      |
| Fedora 42             |     ❌      |     ✅      |     ✅      |
| Fedora 43             |     ❌      |     ✅      |     ✅      |
| Fedora 44             |     ✅      |     ✅      |     ✅      |
| Fedora 45             |     ✅      |     ✅      |     ✅      |

### Ubuntu / Kubuntu (DEB)

| Distribuição                 | Saldo 0.0.x | Saldo 0.1.x | Saldo 0.2.x |
| ---------------------------- | :---------: | :---------: | :---------: |
| Ubuntu 24.04 LTS ou anterior |     ❌      |     ❌      |     ❌      |
| Ubuntu 26.04 LTS             |     ✅      |     ✅      |     ✅      |
| Ubuntu 26.10                 |     ✅      |     ✅      |     ✅      |

Ubuntu 24.04 e anteriores não têm o KDE Frameworks 6.

### Debian (DEB)

| Distribuição             | Saldo 0.0.x | Saldo 0.1.x | Saldo 0.2.x |
| ------------------------ | :---------: | :---------: | :---------: |
| Debian 12 ou anterior    |     ❌      |     ❌      |     ❌      |
| Debian 13 (Trixie)       |     ❌      |     ✅      |     ✅      |
| Debian testing (Forky)   |     ✅      |     ✅      |     ✅      |

Debian 12 e anteriores não têm o KDE Frameworks 6.

</details>

## Conectar o Meu Pluggy

Na primeira vez, o Saldo abre um guia passo a passo (*Conectar o Meu Pluggy*, no menu lateral) com
os nomes exatos dos botões do painel da Pluggy.

O uso pessoal dá um **Client ID**, um **Client Secret** e um **ID de item** por banco conectado (não
existe um token único):

1. Crie uma conta em [meu.pluggy.ai](https://meu.pluggy.ai) e conecte os seus bancos.
2. Em [dashboard.pluggy.ai](https://dashboard.pluggy.ai), abra “Aplicações” e copie o **Client ID**
   da sua aplicação e o **Client Secret** (aparece só uma vez; se não tiver, “Credenciais” →
   “Gerar novo secret”).
3. Clique em ▶ “Iniciar Demo”, depois em “Conectar Conta”, escolha **MeuPluggy** (não o seu banco),
   entre e marque **um** banco em “Selecione a conta”. Cada autorização compartilha um único banco:
   repita para cada banco que quiser (até 5).
4. Copie o **id** de cada item em “Itens Conectados” e cole no Saldo, junto com o Client ID e o
   Secret (pelo guia ou em *Configurações*).

Guia oficial: [https://docs.pluggy.ai/pt/docs/guides/meu-pluggy-personal-use](https://docs.pluggy.ai/pt/docs/guides/meu-pluggy-personal-use)

## Widget do Plasma

Clique com o botão direito no painel → *Adicionar ou gerenciar widgets* → **Saldo**, ou *Configurar
bandeja do sistema → Entradas → Saldo*. O painel mostra o ícone do Saldo ou, se você preferir, o
dinheiro nas contas (fora da bandeja do sistema). O popup tem as abas Resumo, Cartões e Transações;
o clique do meio esconde os valores. Credenciais e conexões ficam no app.

## Como funciona

- **Um núcleo, duas interfaces.** Uma biblioteca C++ (`saldocore`, módulo QML `org.saldo.core`)
  reúne o cliente da Pluggy, a sincronização e um cache SQLite. O app e o widget carregam essa
  biblioteca no próprio processo: não há daemon. Um arquivo de trava garante uma sincronização por
  vez, e o outro processo recarrega quando o cache muda.
- **API da Pluggy.** `POST /auth` troca o Client ID + Secret por uma chave de API, mantida 2 horas
  na memória. Contas, faturas, investimentos e categorias vêm paginados; as transações vêm do
  `GET /v2/transactions`, com cursor. Cada sincronização busca de novo os últimos 7 dias de cada
  conta, para acertar transações pendentes que mudaram ou sumiram; nos cartões, a fatura aberta
  inteira e tudo o que ainda está pendente, porque há bancos que mandam as compras com atraso.
- **Faturas.** A fatura aberta são as compras do cartão que ainda não estão em nenhuma fatura, mas só
  a próxima parcela de cada compra parcelada: há cartões que mandam todas as parcelas futuras de uma
  vez, e elas aparecem à parte, como parcelas futuras.
- **Totais que fecham.** Os valores dos cartões são normalizados para que negativo sempre seja
  dinheiro saindo; transferências entre as suas próprias contas e pagamentos de fatura ficam fora
  de entradas e saídas; cartões que dividem o mesmo limite contam uma vez só (e qualquer cartão pode
  ser excluído).
- **Idioma.** Português ou inglês, em *Configurações → Idioma* (por padrão, o do sistema).
- **Tema.** Claro ou escuro, em *Configurações → Aparência* (por padrão, o do sistema: as cores do
  Plasma, ou o modo escuro do GNOME ou do celular).
- **Interface.** No desktop, os controles do KDE, que seguem o tema do Plasma. No celular, um visual
  próprio: cartões, abas com destaque, painéis que sobem de baixo e campos preenchidos. Os dois vêm
  do design system do app (`src/app/ui/`, módulo QML `org.saldo.ui`); `saldo --demo --page gallery`
  mostra o catálogo dos componentes.

> A documentação da Pluggy é ambígua sobre a unidade dos valores e o sinal das compras no cartão;
> os dados reais vieram em reais e com as compras do cartão positivas, que o Saldo converte em
> dinheiro saindo. A exportação em *Configurações → Dados locais* traz os valores exatamente como a
> Pluggy mandou, para comparar com o app do banco.

## Compilar a partir do código

<details>
<summary>Fedora, Debian / Ubuntu e Android</summary>

### Fedora

Para desenvolver, ou para usar o `main` atual:

```sh
./install.sh                    # instala o que faltar, compila e instala em ~/.local
./install.sh --restart-plasma   # o mesmo e reinicia o plasmashell para o widget aparecer
./install.sh --deps-only        # só instala as dependências (para começar a desenvolver)
```

O `install.sh` lê as dependências do spec do Fedora (`packaging/fedora/saldo.spec`) e só pede
`sudo` quando falta algum pacote. Ele também cria
`~/.config/plasma-workspace/env/saldo.sh`, para o plasmashell achar o plugin QML do widget em
`~/.local`. O `./uninstall.sh` desfaz tudo (`--purge` também apaga o cache, as preferências e a
entrada no chaveiro).

### Outras distribuições

As dependências ficam nos arquivos de empacotamento, a mesma lista que o GitHub Actions usa:
`debian/control` (Debian/Ubuntu) e `packaging/fedora/saldo.spec` (Fedora). Instale com o comando
padrão da sua distribuição, na pasta do código, e compile com o CMake:

```sh
sudo apt build-dep .                                # Debian/Ubuntu
sudo dnf builddep packaging/fedora/saldo.spec       # Fedora (ou ./install.sh --deps-only)

cmake -B build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build
sudo cmake --install build
```

Se faltar algo, o CMake para e lista os pacotes que faltam. Para rodar, também são necessários os
pacotes de execução (`Depends` do `debian/control`, `Requires` do spec): módulos QML do Kirigami e
do KQuickCharts, estilo e ícones do KDE, Qt SVG, driver SQLite do Qt e `secret-tool`. O app
**nunca instala** nada: sem o `secret-tool` (libsecret), ele só mostra um aviso.

### Android

O app (não o widget) roda no Android, com as credenciais no Android Keystore. Os APKs são
compilados com o KDE Craft no contêiner Android do KDE: `tools/build-apk.sh --docker` gera um
localmente e `tools/sign-apk.sh` assina. A configuração da assinatura está no `CLAUDE.md`.

</details>

## Contribuir

Problemas e ideias são bem-vindos nas
[issues](https://github.com/hernique33comiitei/saldo/issues/new/choose). **Nunca cole** o Client ID,
o Client Secret, os IDs de item nem valores reais das suas contas: para mostrar um problema, use
`saldo --demo` ou troque os números. Falhas de segurança vão por um
[aviso privado](https://github.com/hernique33comiitei/saldo/security/advisories/new) (veja
[SECURITY.md](SECURITY.md)).

Para mexer no código: `./install.sh --deps-only`, depois
`cmake -B build -G Ninja -DBUILD_TESTING=ON && cmake --build build && QT_QPA_PLATFORM=offscreen ctest --test-dir build`.
As convenções do projeto (em inglês) estão no [`CLAUDE.md`](CLAUDE.md).

## Licença

[MIT](LICENSE): use, modifique e distribua à vontade, inclusive em outros projetos; só mantenha o
aviso de copyright. O Saldo é um projeto independente, sem vínculo com a Pluggy.
