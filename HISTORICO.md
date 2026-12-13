# Histórico do CounterSte

## 13/12/2026 — Cronômetro, ajuste de minutos e contagem regressiva

Partimos de um cronômetro crescente no ESP32 e acrescentamos uma regressiva configurável pelos mesmos dois botões. A escolha é feita em **minutos inteiros**, com retorno visual no display TM1637. O botão Start/Stop usa o GPIO 25 e o Ajuste/Reset usa o GPIO 26. Ambos usam `INPUT_PULLUP`: solto é `HIGH` e apertado é `LOW`.

### Como os botões ficaram

| Situação | Ação | Resultado |
|---|---|---|
| Cronômetro ou regressiva em andamento | Apertar o 25 | Pausa. Outro aperto retoma do mesmo ponto. |
| Cronômetro ou regressiva pausada | Segurar o 26 por 2 segundos | Entra no ajuste e pisca o valor já programado. A primeira configuração começa em `00:00`. |
| Durante o ajuste | Dar um toque curto no 26 | Ao soltar, acrescenta 1 minuto. Soltar o aperto longo que abriu o ajuste não acrescenta um minuto. |
| Durante o ajuste, com minutos escolhidos | Apertar o 25 | Confirma o valor, encerra o pisca e inicia a regressiva. Para 5 minutos, o visor passa de `05:00` para `04:59` após um segundo. Ao chegar a `00:00`, a contagem para. |
| Fora do ajuste | Dar um toque curto no 26 | Ao soltar, zera o tempo decorrido e os minutos programados. Se estava pausado, fica em `00:00`. Se estava rodando, começa a contar para cima a partir de zero. |

**Decisão final sobre o reset.** Se o timer foi programado para 5 minutos e pausado em `03:20`, segurar o 26 por 2 segundos reabre o ajuste em `05:00`, piscando. Decidimos manter esse comportamento. Para apagar a programação enquanto o timer está pausado, basta um toque curto no 26 fora do ajuste.

### Como o programa calcula e mostra o tempo

- `rodando` controla se o programa soma tempo a `tempoDecorrido`. Esse valor é medido em milissegundos. O tempo que o dedo fica no botão é medido separadamente, a partir de `inicioPressao26`.
- `minutosDefinidos` guarda a escolha feita com o botão 26. Na regressiva, o programa multiplica esse valor por 60 e desconta os segundos decorridos. Por exemplo, após 2 segundos de um timer de 5 minutos, restam 298 segundos, ou `04:58`.
- Para montar o visor, a divisão por 60 dá os minutos inteiros e o resto da divisão (`% 60`) dá os segundos. Em `MM:SS`, os dois pontos são acesos com `0x40`. Durante o ajuste, o visor alterna meio segundo aceso e meio segundo apagado.

### Como retomar a conversa

“PR” significa **próximo passo**. Trabalhar um passo por vez, indicar o local exato no código e explicar o que cada mudança faz no fluxo do `loop()`. A edição do código fica com o usuário, salvo pedido explícito. Os testes dos botões usam o visor, sem depender do monitor serial.
