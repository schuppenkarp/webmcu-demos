/* Keep the ordinary reset path and route timer events through Task. */
// webMCU FPU startup: before RAM initialization and C++ constructors.
// The included reset path provides this initialization.
.equ WEBMCU_TASK_TIMER_VECTORS, 1
.include "HAL_Lib/uC/startup-mini-project.inc"
