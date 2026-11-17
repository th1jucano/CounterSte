#include <Arduino.h>
#include <TM1637Display.h>

TM1637Display display(18,19);

const int botaoStartStop = 25;
const int botaoSetReset = 26;
bool rodando = false;
int estadoAnteriorStartStop = HIGH;
unsigned long tempoDecorrido = 0;
unsigned long instanteAnterior = 0;

void setup() {

  Serial.begin(115200);
  display.setBrightness(7);
  display.showNumberDec(1234);
  pinMode(botaoStartStop, INPUT_PULLUP);
  pinMode(botaoSetReset, INPUT_PULLUP);

}

void loop() {
  unsigned long instanteAtual = millis();
  if (rodando) { 
    tempoDecorrido += instanteAtual - instanteAnterior;
  }
  instanteAnterior = instanteAtual;

  unsigned long segundosTotais = tempoDecorrido / 1000;
  unsigned long minutos = segundosTotais / 60;
  unsigned long segundos = segundosTotais % 60;
  display.showNumberDecEx(minutos * 100 + segundos, 0x40, true);
  int estadoAtualStartStop = digitalRead(botaoStartStop);

  if (estadoAnteriorStartStop == HIGH  && estadoAtualStartStop == LOW) {
    rodando = !rodando;
  }
  estadoAnteriorStartStop = estadoAtualStartStop;
  // Serial.println(rodando);
  // Serial.println(instanteAtual);
  // Serial.println(tempoDecorrido);
  // Serial.println(instanteAnterior);

}
 
