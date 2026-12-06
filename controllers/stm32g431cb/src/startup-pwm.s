/* Keep the ordinary reset path and select the PWM library's timer vectors. */
// webMCU FPU startup: before RAM initialization and C++ constructors.
// The included reset path provides this initialization.
.equ WEBMCU_PWM_VECTOR_TABLE, 1
.include "HAL_Lib/uC/startup-mini-project.inc"
