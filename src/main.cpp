#include <Arduino.h>
#include <TM1637Display.h>

TM1637Display display(18,19);

void setup() {

  display.setBrightness(3);
  display.showNumberDec(1234);

}

void loop() {
  // put your main code here, to run repeatedly:
}
