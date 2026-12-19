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

void setup() {

  Serial.begin(115200);
  display.setBrightness(7);
  display.showNumberDec(573);
  delay(2000);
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
  if (rodando) { 
    tempoDecorrido += instanteAtual - instanteAnterior;
  }
  instanteAnterior = instanteAtual;

  unsigned long segundosTotais = tempoDecorrido / 1000;
  unsigned long duracaoTotal = minutosDefinidos * 60;
  unsigned long segundosRestantes = 0;
  if (segundosTotais < duracaoTotal){
    segundosRestantes = duracaoTotal - segundosTotais;
  }
  if (minutosDefinidos > 0){
    segundosTotais = segundosRestantes;
    if (rodando && segundosRestantes == 0){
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
    if (instanteAtual % 1000 < 500){
      display.showNumberDecEx(minutosDefinidos * 100, 0x40, true);
    }else{
      display.clear();
    }
  }else{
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
    if (alarmeAtivo){
      noBip();
      estadoAnteriorStartStop = estadoAtualStartStop;
      return;
    }
    bip();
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

  if (!rodando && !ajustandoMinutos && estadoAtualSetReset == LOW){
    if (instanteAtual - inicioPressao26 >= 2000){
      ajustandoMinutos = true;
      ultimoIncremento = instanteAtual;
    }
  }
  if (ajustandoMinutos && estadoAtualSetReset == LOW && (instanteAtual - inicioPressao26 >= 2000) && (instanteAtual - ultimoIncremento >= 500)) {
    minutosDefinidos++;
    ultimoIncremento = instanteAtual;
  }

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
 
