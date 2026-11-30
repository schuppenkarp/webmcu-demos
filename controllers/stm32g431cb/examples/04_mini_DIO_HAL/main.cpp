#include "HAL.hpp"

extern "C" int main() {
  while (true) {
    bool buttonPressed = !uC.DI.read(PC15);    // check if button ist pressed or not

    if(buttonPressed) uC.DO.write(PB2, false ); // red LED off
    else              uC.DO.write(PB2, true  ); // red LED on         
  }
}
