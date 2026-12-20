#include <Arduino.h>
#include <TM1637Display.h>

TM1637Display display(18,19);

const int botaoStartStop = 25;
const int botaoSetReset = 26;
const int pinnoBuzzer = 27;
constexpr unsigned int frequenciaBipHz = 3000;
constexpr unsigned long duracaoBipMs = 100;
bool rodando = false;
int estadoAnteriorStartStop = HIGH;
int estadoAnteriorSetReset = HIGH;
unsigned long tempoDecorrido = 0;
unsigned long instanteAnterior = 0;
unsigned long inicioPressao26 = 0;
unsigned long ultimoIncremento = 0;
bool ajustandoMinutos = false;
unsigned int minutosDefinidos = 0;
bool alarmeAtivo = false;
unsigned long instanteUltimoBip = 0;
unsigned int bipsOnGroup = 0;

void mostrarNomeInicial() {
  // On a seven-segment display, Stefan reads most clearly as "StEFAn".
  const uint8_t letraS = SEG_A | SEG_F | SEG_G | SEG_C | SEG_D;
  const uint8_t letraT = SEG_F | SEG_G | SEG_E | SEG_D;
  const uint8_t letraE = SEG_A | SEG_F | SEG_G | SEG_E | SEG_D;
  const uint8_t letraF = SEG_A | SEG_F | SEG_G | SEG_E;
  const uint8_t letraA = SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;
  const uint8_t letraN = SEG_E | SEG_G | SEG_C;

  // Blank digits let the name enter from the right and leave on the left.
  const uint8_t nome[] = {0, 0, 0, letraS, letraT, letraE, letraF, letraA, letraN, 0, 0, 0};
  const uint8_t larguraVisor = 4;
  for (size_t inicio = 0; inicio + larguraVisor <= sizeof(nome); ++inicio) {
    display.setSegments(&nome[inicio], larguraVisor);
    delay(300);
  }
}

void setup() {

  Serial.begin(115200);
  display.setBrightness(7);
  mostrarNomeInicial();
  // The internal pull-ups keep both inputs HIGH until a button is pressed.
  pinMode(botaoStartStop, INPUT_PULLUP);
  pinMode(botaoSetReset, INPUT_PULLUP);
  pinMode(pinnoBuzzer, OUTPUT);

}

void bip(){
  tone(pinnoBuzzer, frequenciaBipHz, duracaoBipMs);
}

void noBip(){
  alarmeAtivo = false;
  noTone(pinnoBuzzer);
}

unsigned long atualizarTempo(unsigned long instanteAtual) {
  // Track each loop interval so time spent paused is excluded when the timer resumes.
  if (rodando) { 
    tempoDecorrido += instanteAtual - instanteAnterior;
  }
  instanteAnterior = instanteAtual;

  // With no preset, show elapsed time. With a preset, count down to zero.
  unsigned long segundosTotais = tempoDecorrido / 1000;
  unsigned long duracaoTotal = minutosDefinidos * 60;
  unsigned long segundosRestantes = 0;
  if (segundosTotais < duracaoTotal){
    segundosRestantes = duracaoTotal - segundosTotais;
  }
  if (minutosDefinidos > 0){
    segundosTotais = segundosRestantes;
    if (rodando && segundosRestantes == 0){
      // Play the first beep immediately. The main loop schedules the rest of the group.
      rodando = false;
      alarmeAtivo = true;
      bip();
      bipsOnGroup = 1;
      instanteUltimoBip = instanteAtual;
    }
  }
  return segundosTotais;
}

void atualizarVisor(unsigned long instanteAtual, unsigned long segundosTotais) {
  unsigned long minutos = segundosTotais / 60;
  unsigned long segundos = segundosTotais % 60;
  if (ajustandoMinutos){
    // Blink the whole display while the user selects the countdown duration.
    if (instanteAtual % 1000 < 500){
      display.showNumberDecEx(minutosDefinidos * 100, 0x40, true);
    }else{
      display.clear();
    }
  }else{
    // In the MM:SS display, 0x40 lights the colon. Blink it while the timer runs.
    int doisPontos = 0x40;

    if (rodando && tempoDecorrido % 1000 >= 500) {
      doisPontos = 0;
    }

    display.showNumberDecEx(minutos * 100 + segundos, doisPontos, true);
  }
}

void lerBotaoStartStop() {
  int estadoAtualStartStop = digitalRead(botaoStartStop);

  if (estadoAnteriorStartStop == HIGH  && estadoAtualStartStop == LOW) {
    // A press during the alarm silences it and leaves the timer stopped.
    if (alarmeAtivo){
      noBip();
      tempoDecorrido = 0;
      minutosDefinidos = 0;
      estadoAnteriorStartStop = estadoAtualStartStop;
      return;
    }
    bip();
    // Start a fresh countdown after setting the minutes. Otherwise toggle run/pause.
    if (ajustandoMinutos){
      ajustandoMinutos = false;
      tempoDecorrido = 0;
      rodando = true;
    }else{
      rodando= !rodando;
    }
  }
  estadoAnteriorStartStop = estadoAtualStartStop;
}

void lerBotaoAjusteReset(unsigned long instanteAtual) {
  int estadoAtualSetReset = digitalRead(botaoSetReset);

  if (estadoAnteriorSetReset == HIGH && estadoAtualSetReset == LOW){
    if (alarmeAtivo){
      noBip();
    }else{
      bip();
    }
    inicioPressao26 = instanteAtual;
  }

  // Hold Set/Reset for two seconds while stopped to enter minute selection.
  if (!rodando && !ajustandoMinutos && estadoAtualSetReset == LOW){
    if (instanteAtual - inicioPressao26 >= 2000){
      ajustandoMinutos = true;
      ultimoIncremento = instanteAtual;
    }
  }
  // During a long press, add one minute every half second.
  if (ajustandoMinutos && estadoAtualSetReset == LOW && (instanteAtual - inicioPressao26 >= 2000) && (instanteAtual - ultimoIncremento >= 500)) {
    minutosDefinidos++;
    ultimoIncremento = instanteAtual;
  }

  // On release, a short press adds one minute in setup or clears the timer in normal use.
  if (estadoAnteriorSetReset == LOW && estadoAtualSetReset == HIGH){
    unsigned long duracao = instanteAtual - inicioPressao26;
    if (duracao < 2000) {
      if (ajustandoMinutos){
        minutosDefinidos++;
      }else{
        tempoDecorrido = 0;
        minutosDefinidos = 0;
      }
    }
  }

  estadoAnteriorSetReset = estadoAtualSetReset;
}

void loop() {
  unsigned long instanteAtual = millis();
  unsigned long segundosTotais = atualizarTempo(instanteAtual);
  atualizarVisor(instanteAtual, segundosTotais);
  lerBotaoStartStop();
  lerBotaoAjusteReset(instanteAtual);
  // Measure from the start of each beep. After the third beep, wait longer before repeating.
  unsigned long intervaloBipMs = (bipsOnGroup == 3)? 1000 : 150;
  if (alarmeAtivo && instanteAtual - instanteUltimoBip>= intervaloBipMs){
    bip();
    bipsOnGroup = (bipsOnGroup == 3)? 1: bipsOnGroup + 1;
    instanteUltimoBip = instanteAtual;
  }

  Serial.println(rodando);
  Serial.println(instanteAtual);
  Serial.println(tempoDecorrido);
  Serial.println(instanteAnterior);

}
 
