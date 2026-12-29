#pragma once
#include <Arduino.h>
#include "ButtonEdges.h"
#if !defined(MM_NRF52)
#include <esp_timer.h>
#endif
// The single button of a board (pressed = LOW), sampled by a timer that runs while the main loop stands still.
// Not a pin interrupt: on the T114 the button's pin (P1.10) raised no GPIOTE events, and light sleep on ESP32
// needs the interrupt type of the pin. Included by the board's Hardware file only.
namespace button {
static ButtonEdges edges;static int pin=-1;
static constexpr uint32_t SampleMs=10;
#if defined(MM_NRF52)
static TimerHandle_t timer=nullptr;
static void stop(){if(timer)xTimerStop(timer,0);} // the board turns off: nothing wakes the CPU but its own poll
static void lock(){taskENTER_CRITICAL();}
static void unlock(){taskEXIT_CRITICAL();}
#else
static portMUX_TYPE mux=portMUX_INITIALIZER_UNLOCKED;
static void lock(){portENTER_CRITICAL(&mux);}
static void unlock(){portEXIT_CRITICAL(&mux);}
#endif
static void sample(){bool pressed=digitalRead(pin)==LOW;uint32_t now=millis();lock();edges.edge(pressed,now);unlock();}
static void begin(int p){
  if(p<0||pin>=0)return;pin=p;pinMode(p,INPUT_PULLUP);
#if defined(MM_NRF52)
  timer=xTimerCreate("button",pdMS_TO_TICKS(SampleMs),pdTRUE,nullptr,[](TimerHandle_t){sample();});if(timer)xTimerStart(timer,0);
#else
  esp_timer_create_args_t a={};a.callback=[](void*){sample();};a.name="button";a.skip_unhandled_events=true;
  esp_timer_handle_t t=nullptr;if(esp_timer_create(&a,&t)==ESP_OK)esp_timer_start_periodic(t,SampleMs*1000);
#endif
}
static int read(){if(pin<0)return 0;sample();lock();int key=edges.next(millis());unlock();return key;} // also works without the timer
}
