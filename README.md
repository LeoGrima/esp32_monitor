# Painel de mesa ESP32-S3 (ES3C28P 2.8")

Firmware para o módulo **ES3C28P** (ESP32-S3 + tela IPS 2.8" 240x320 com toque capacitivo) que mostra, em telas cheias que se alternam:

| Tela | Conteúdo | Fonte dos dados |
|---|---|---|
| Relógio | Relógio digital com segundos, dia da semana e data completa com ano | NTP |
| Fusos | Hora local e de até 3 cidades, com a diferença e o horário de verão | NTP |
| Clima | Temperatura, máxima/mínima, condição e chuva nas próximas 12 h | Open-Meteo |
| Dólar | Cotação PTAX, variação do dia, barras da semana e euro | Banco Central (PTAX) |
| Cripto | Preço e variação em 24 h (até 4 moedas) | CoinGecko |
| Bolsa | Ibovespa, S&P 500 e Nasdaq (ou ações) | Yahoo Finance |
| Notícias | Manchete e duas chamadas seguintes | RSS (g1 por padrão) |
| YouTube | Vídeos recentes do canal: miniatura, título e idade | RSS do canal |
| Bateria | Carga, tensão, tempo restante e ritmo de carga ou descarga | ADC do módulo |

Nenhuma das fontes exige chave de API.

![Telas](docs/preview/overview.png)

## Como usar

1. Instale o [PlatformIO](https://platformio.org/install) (extensão do VS Code ou `pip install platformio`).
2. Ajuste cidade, moedas, ações, feed e telas em `include/app_config.h`.
3. Conecte o módulo pela USB-C e grave:

```bash
pio run -t upload
```

4. Na primeira vez, a tela lista as redes Wi-Fi (2.4 GHz): toque na sua, digite a senha no teclado e confirme em **OK**. A rede fica gravada na placa.

Para trocar de rede depois, segure o botão **BOOT** por 2 segundos.

Se a porta não aparecer, entre em modo de gravação: segure **BOOT**, pressione e solte **RESET**, solte **BOOT**.

**Navegação:** as telas trocam sozinhas a cada 15 s. Toque no terço esquerdo para voltar; no restante da tela (ou um toque curto no botão BOOT) para avançar.

## Configuração (`include/app_config.h`)

| Constante | Função |
|---|---|
| `kScreens` | Telas exibidas e a ordem |
| `kScreenRotationSeconds` | Tempo por tela (`0` = só pelo toque) |
| `kDisplayRotation`, `kBrightness` | Orientação (1 ou 3) e brilho |
| `kDetectLocation` | Detecta cidade e fuso horário pelo endereço de rede (ipwho.is) |
| `kCityName`, `kLatitude`, `kLongitude` | Local usado se a detecção estiver desligada ou falhar |
| `kTimezone` | Fuso horário de reserva |
| `kCoins`, `kCryptoCurrency` | Moedas da tela Cripto |
| `kStocks` | Ativos da tela Bolsa (ações da B3 terminam em `.SA`) |
| `kNewsFeedUrl`, `kNewsSource` | Feed RSS de notícias |
| `kYoutubeChannelId` | Canal do YouTube; **vazio desativa a tela** |
| `kWorldCities` | Cidades da tela de fusos |
| `kBatteryDividerRatio` | Calibração da leitura de tensão da bateria |
| `k...IntervalMs` | Intervalos de atualização |

## Estrutura

```
include/
  app_config.h          ajustes do painel
  board_pins.h          pinagem do módulo
  secrets.example.h     opcional: rede padrão para placas sem toque (ES3N28P)
src/
  main.cpp              inicialização, tarefa de rede e laço de desenho
  display/              configuração do display, toque e backlight (LovyanGFX)
  power/                leitura e estimativa da bateria
  net/                  configuração do Wi-Fi pela tela e credenciais gravadas na placa
  data/                 HTTP, serviços (busca) e parsers (interpretação) de cada fonte
  model/                estruturas de dados compartilhadas
  ui/                   telas, componentes, tema e fontes embutidas
tools/
  generate_fonts.py     gera as fontes (Inter) embutidas em src/ui/fonts
  simulator/            renderiza as telas no PC e gera docs/preview
  test_parsers.cpp      testes no PC: parsers, fusos e bateria
  run_tests.sh          compila e roda os testes
docs/
  hardware.md           resumo do manual e mapa de pinos
```

**Funcionamento:** a rede roda em uma tarefa separada (núcleo 0) e publica os dados em um estado protegido por mutex; o laço principal desenha a tela inteira em um buffer na PSRAM e envia ao display de uma vez, sem piscar. Quando uma atualização falha, o último dado válido permanece e a busca é repetida em 30 s.

## Ferramentas de desenvolvimento

Depois do primeiro `pio run` (que baixa as bibliotecas):

```bash
tools/simulator/build_preview.sh
```

```bash
tools/run_tests.sh
```

O teste aceita uma pasta com respostas reais salvas (nomes dos arquivos no início de `tools/test_parsers.cpp`).

A cada envio ao GitHub, o fluxo `.github/workflows/build.yml` compila o firmware, roda os testes e o simulador.

## Limitações conhecidas

- As conexões HTTPS não validam o certificado do servidor (dados públicos, somente leitura).
- Com a detecção de local ligada, o fuso é refeito a cada 24 h: a troca de horário de verão pode levar até um dia para aparecer.
- Cada resposta é lida até 96 KB: nos feeds grandes (o do g1 tem ~460 KB) só o começo é usado, o que cobre as manchetes exibidas.
- A PTAX só é publicada em dias úteis; fora do pregão a tela mostra o último boletim.
- A tela do YouTube mostra os vídeos recentes do canal; reproduzir vídeo não é viável neste hardware.
- Emojis em títulos são omitidos (a fonte cobre o alfabeto latino com acentos).
- A bateria é estimada só pela tensão: o módulo não tem sinal de "carregando" nem medidor de corrente. A porcentagem fica um pouco alta durante a carga, e o tempo restante aparece depois de alguns minutos de leitura.

## Apps que dependem de um computador ou de conta

Estas telas da loja de referência não foram incluídas porque os dados não estão em uma API pública que o ESP32 alcance sozinho:

| App | Motivo |
|---|---|
| Meu computador, Docker, Notificações, Planos, Project Genesis, Tocando agora | Os dados vivem no computador; exigem um programa auxiliar enviando-os pela rede |
| Agenda | Exige login (Google/Microsoft) ou leitura completa de arquivos `.ics` com eventos recorrentes |
| Encomendas, Ordo, beeRota Clima | Dependem de serviços de terceiros sem API pública documentada ou de conta própria |
