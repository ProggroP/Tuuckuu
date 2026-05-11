#include <pebble.h>
#pragma once

// A structure containing our settings
typedef struct ClaySettings {
  int activity;
  int steps;
  int time;
  int seconds;
  int style;
} __attribute__((__packed__)) ClaySettings;

// Original (Chalk = 180x180 reference)
static const GPathInfo MINUTE_HAND = {
  2, 
  (GPoint []) {
    { 0 , 0 },
    { 0 , -81 },
  }
};
static const GPathInfo MINUTE_HAND_BASALT = {
  2, 
  (GPoint []) {
    { 0 , 0 },
    { 0 , -65 },
  }
};
static const GPathInfo HOUR_HAND = {
  2, (GPoint []){
    {0, 0  },
    {0, -55},
  }
};
static const GPathInfo HOUR_HAND_BASALT = {
  2, (GPoint []){
    {0, 0  },
    {0, -45},
  }
};
static const GPathInfo ACTIVITY_HAND = {
  2, (GPoint []){
    {0, 0},
    {0, -32},
  }
};
static const GPathInfo BATTERY_HAND = {
  2, (GPoint []){
    {0, 0},
    {0, -20},
  }
};

// NEU: Emery (200x228) - Faktor ~1.27 zur 180er-Referenz
static const GPathInfo MINUTE_HAND_EMERY = {
  2, (GPoint []) { { 0, 0 }, { 0, -103 } }
};
static const GPathInfo HOUR_HAND_EMERY = {
  2, (GPoint []) { { 0, 0 }, { 0, -70 } }
};
static const GPathInfo ACTIVITY_HAND_EMERY = {
  2, (GPoint []) { { 0, 0 }, { 0, -41 } }
};
static const GPathInfo BATTERY_HAND_EMERY = {
  2, (GPoint []) { { 0, 0 }, { 0, -25 } }
};

// NEU: Gabbro (260x260) - Faktor ~1.44 zur 180er-Referenz
static const GPathInfo MINUTE_HAND_GABBRO = {
  2, (GPoint []) { { 0, 0 }, { 0, -117 } }
};
static const GPathInfo HOUR_HAND_GABBRO = {
  2, (GPoint []) { { 0, 0 }, { 0, -79 } }
};
static const GPathInfo ACTIVITY_HAND_GABBRO = {
  2, (GPoint []) { { 0, 0 }, { 0, -46 } }
};
static const GPathInfo BATTERY_HAND_GABBRO = {
  2, (GPoint []) { { 0, 0 }, { 0, -29 } }
};

static const GPathInfo BLUETOOTH_SIGN = {
  8, (GPoint []){
    {   0,   0 },
    { - 2, -2 },
    {  2,  2 },
    {   0,  4 },
    {   0, -4 },
    {  2, -2 },
    { -2,  2 },
    {   0,   0 }  
  }
};