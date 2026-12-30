#pragma once
constexpr int SLEEP_MODE_PWR_DOWN = 4;
inline int sleepMode = 0;
inline bool sleepEnabled = false;
inline void set_sleep_mode(int mode) { sleepMode = mode; }
inline void sleep_enable() { sleepEnabled = true; }
inline void sleep_disable() { sleepEnabled = false; }
void sleep_cpu();
