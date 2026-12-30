#pragma once
inline bool interruptsOn = true;
inline void cli() { interruptsOn = false; }
inline void sei() { interruptsOn = true; }
#define ISR(name) void name()
