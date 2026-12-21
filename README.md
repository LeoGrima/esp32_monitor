# Painel de mesa ESP32-S3 (ES3C28P 2.8")

Firmware para o módulo **ES3C28P** (ESP32-S3 + tela IPS 2.8" 240x320 com toque capacitivo) que mostra, em telas cheias que se alternam:

| Tela | Conteúdo | Fonte dos dados |
|---|---|---|
| Relógio | Relógio digital com segundos, dia da semana e data completa com ano | NTP |
| Fusos | Hora local e de até 3 cidades, com a diferença e o horário de verão | NTP |
| Clima | Temperatura, máxima/mínima, condição e chuva nas próximas 12 h | Open-Meteo (local por ipwho.is) |
| Dólar | Cotação PTAX, variação do dia, barras da semana e euro | Banco Central (PTAX) |
| Cripto | Preço e variação em 24 h (até 4 moedas) | CoinGecko |
| Bolsa | Ibovespa, S&P 500 e Nasdaq (ou ações) | Yahoo Finance |
| Agro MT | Soja, milho e algodão: preço médio de Mato Grosso, variação e faixa entre as cidades | IMEA |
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

**Navegação:** as telas trocam sozinhas a cada 40 s (a Agro MT fica 45 s e a de Notícias, 20 s). Toque no terço esquerdo para voltar; no restante da tela (ou um toque curto no botão BOOT) para avançar. Por padrão, entre 22h e 7h o brilho é reduzido.

### Atualização pelo Wi-Fi (OTA)

Depois da primeira gravação pela USB, dá para gravar pela rede:

1. Copie `include/secrets.example.h` para `include/secrets.h` (fica fora do Git) e defina `kOtaPassword`.
2. Grave uma vez pela USB, para a placa conhecer a senha.
3. Daí em diante, com o computador na mesma rede:

```bash
PAINEL_OTA_PASSWORD=sua_senha pio run -e es3c28p_ota -t upload
```

A tela mostra o progresso e a placa reinicia ao terminar. Sem senha, a atualização pelo Wi-Fi fica desativada. Se `painel-esp32.local` não for encontrado, use o IP da placa em `upload_port` no `platformio.ini`.

### Monitor serial

```bash
pio device monitor
```

A cada 5 minutos aparece uma linha `[memoria]` com a memória livre, o maior bloco disponível, a PSRAM e a pilha livre da tarefa de rede. Valores caindo sem parar indicam vazamento; pilha livre abaixo de ~2 KB pede aumentar `kNetworkTaskStack` em `src/main.cpp`. Falhas de HTTP também aparecem ali.

## Configuração (`include/app_config.h`)

| Constante | Função |
|---|---|
| `kScreens` | Telas exibidas e a ordem |
| `kScreenRotationSeconds` | Tempo por tela (`0` = só pelo toque) |
| `kScreenDurations` | Telas com tempo próprio (Agro MT: 45 s; Notícias: 20 s) |
| `kDisplayRotation`, `kBrightness` | Orientação (1 ou 3) e brilho |
| `kNightBrightness`, `kNightStartHour`, `kNightEndHour` | Brilho noturno e o horário em que vale (`kNightBrightness = kBrightness` desativa) |
| `kOtaHostname` | Nome da placa na rede para a atualização pelo Wi-Fi (`<nome>.local`) |
| `kDetectLocation` | Detecta cidade e fuso horário pelo endereço de rede (ipwho.is) |
| `kCityName`, `kLatitude`, `kLongitude` | Local usado se a detecção estiver desligada ou falhar |
| `kTimezone` | Fuso horário de reserva |
| `kCoins`, `kCryptoCurrency` | Moedas da tela Cripto |
| `kStocks` | Ativos da tela Bolsa (ações da B3 terminam em `.SA`) |
| `kCommodities` | Produtos da tela Agro (cadeia e indicador do IMEA) |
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
  secrets.example.h     opcional: rede padrão (placas sem toque) e senha da atualização pelo Wi-Fi
src/
  main.cpp              inicialização, tarefa de rede e laço de desenho
  display/              configuração do display, toque e backlight (LovyanGFX)
  power/                leitura e estimativa da bateria
  net/                  Wi-Fi pela tela, credenciais gravadas na placa e atualização pelo Wi-Fi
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
  preview/              imagens das telas geradas pelo simulador
.github/workflows/
  build.yml             compila, testa e roda o simulador a cada envio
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
- A API do IMEA devolve todo o histórico de cada cadeia (~3 MB nas três): a resposta é lida em pedaços, guardando só o preço disponível mais recente, e a consulta é feita a cada 2 h. O IMEA publica uma vez por dia útil; a data aparece no canto da tela. A API não é documentada e pode mudar.
- A PTAX só é publicada em dias úteis; fora do pregão a tela mostra o último boletim.
- A tela do YouTube mostra os vídeos recentes do canal; reproduzir vídeo não é viável neste hardware.
- Emojis em títulos são omitidos (a fonte cobre o alfabeto latino com acentos).
- A bateria é estimada só pela tensão: o módulo não tem sinal de "carregando" nem medidor de corrente. A porcentagem fica um pouco alta durante a carga, e o tempo restante aparece depois de alguns minutos de leitura.
