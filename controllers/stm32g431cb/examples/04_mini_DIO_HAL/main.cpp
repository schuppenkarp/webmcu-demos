#include "HAL_Lib/HAL.hpp"

/**
 * @brief Demonstriert digitalen Ein- und Ausgang über die Mini-HAL.
 */
extern "C" int main() {
  while (true) {
    bool buttonPressed = !uC.DI.read(PC15);    // check if button ist pressed or not

    if(buttonPressed) uC.DO.write(PB2, false ); // red LED off
    else              uC.DO.write(PB2, true  ); // red LED on         
  }
}
