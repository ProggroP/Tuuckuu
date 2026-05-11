#include <pebble.h>
#include "main.h"

static Window *s_window;
static Layer *s_hands_layer, *s_dot_layer, *s_window_root, *s_number_layer, *s_activity_layer, *s_second_layer;
static GPath *minute_hand;
static GPath *hour_hand;
static GPath *activity_hand;
static GPath *battery_hand;
static GPath *bluetooth_sign;
static GPath *second_hand;
static GBitmap *flag;

static GColor backcolor;
static GColor handcolor;
static GColor hdotcolor;
static GColor stepcolor;
static GColor stepdialcolor;
static GColor sdotcolor;
static GColor markcolor;
static GColor titlecolor;
static GColor subtitlecolor;
static GColor handinnercolor;

// NEU: Plattformspezifische Geometrie-Konstanten
// Skalierungsfaktor relativ zur 180x180 Chalk-Referenz
#if defined(PBL_PLATFORM_GABBRO)
  #define DIAL_SIZE        260
  #define COMP_SIZE         52   // Komplikations-Layer-Größe (72*1.44 ≈ 104, aber innen 52 für battery)
  #define COMP_SIZE_TOP    104   // Top/Bottom Komplikationen (72*1.44)
  #define TOP_DIAL_RADIUS   50   // war 35
  #define TOP_DIAL_OFFSET   59   // war 41 (vom Center nach oben)
  #define BOT_DIAL_OFFSET   59   // war 41 (vom Center nach unten)
  #define SIDE_DIAL_RADIUS  20   // war 14
  #define SIDE_DIAL_X       55   // war 38 (Abstand vom linken Rand)
  #define HOUR_HAND_WIDTH   10   // war 7
  #define MIN_HAND_WIDTH    10   // war 7
  #define SEC_HAND_WIDTH     4   // war 3
  #define CENTER_DOT_OUTER   9   // war 6
  #define CENTER_DOT_INNER   4   // war 3
  #define HOUR_TICK_WIDTH    7   // war 5
  #define MIN_TICK_WIDTH     4   // war 3
  #define HOUR_TICK_INSET   26   // war 18
  #define MIN_TICK_INSET    14   // war 10
#elif defined(PBL_PLATFORM_EMERY)
  #define DIAL_SIZE        200   // wir nutzen die 200 Breite als Referenz
  #define COMP_SIZE         46
  #define COMP_SIZE_TOP     91   // 72*1.27
  #define TOP_DIAL_RADIUS   44   // 35*1.27
  #define TOP_DIAL_OFFSET   52   // 41*1.27
  #define BOT_DIAL_OFFSET   52
  #define SIDE_DIAL_RADIUS  18   // 14*1.27
  #define SIDE_DIAL_X       48   // 38*1.27
  #define HOUR_HAND_WIDTH    9
  #define MIN_HAND_WIDTH     9
  #define SEC_HAND_WIDTH     4
  #define CENTER_DOT_OUTER   8
  #define CENTER_DOT_INNER   4
  #define HOUR_TICK_WIDTH    6
  #define MIN_TICK_WIDTH     4
  #define HOUR_TICK_INSET   23
  #define MIN_TICK_INSET    13
#else
  // Chalk / Basalt / Diorite / Aplite - Originalwerte
  #define DIAL_SIZE        180
  #define COMP_SIZE         32
  #define COMP_SIZE_TOP     72
  #define TOP_DIAL_RADIUS   35
  #define TOP_DIAL_OFFSET   41
  #define BOT_DIAL_OFFSET   41
  #define SIDE_DIAL_RADIUS  14
  #define SIDE_DIAL_X       38
  #define HOUR_HAND_WIDTH    7
  #define MIN_HAND_WIDTH     7
  #define SEC_HAND_WIDTH     3
  #define CENTER_DOT_OUTER   6
  #define CENTER_DOT_INNER   3
  #define HOUR_TICK_WIDTH    5
  #define MIN_TICK_WIDTH     3
  #define HOUR_TICK_INSET   18
  #define MIN_TICK_INSET    10
#endif

// key for saving configuration
#define NUM_STEPS_KEY 1
#define NUM_STYLE_KEY 2
#define NUM_TIME_KEY 3
#define NUM_ACT_KEY 4
#define NUM_SECOND_KEY 5
#define NUM_INDICATOR_KEY 6
#define NUM_BLUETOOTH_KEY 7
#define NUM_BUZZER_KEY 8
#define NUM_DISTANCE_KEY 9

// defaults if persistent values is empty
#define NUM_STEPS 5000
#define NUM_TIME  60
#define NUM_STYLE 7
#define NUM_ACT   0
#define NUM_SECOND 0
#define NUM_INDICATOR 0
#define NUM_BLUETOOTH 0
#define NUM_BUZZER 0
#define NUM_DISTANCE 2500

int32_t dailySteps      = 0;
int32_t dailyMins       = 0;
int32_t dailyDistance   = 0;
int32_t activityType    = 0;
int32_t colorStyle      = 7;
int32_t showSecond      = 0;
int32_t indicator       = 0;
int32_t bluetooth       = 0;
int buzzer = 0;

static void setColors(int set) {
  // ... (UNVERÄNDERT - lasse ich aus Platzgründen weg, ist identisch zum Original)
  switch(set) {
    case 0:   // dark
      window_set_background_color(s_window, GColorBlack);
      backcolor = GColorBlack;
      handcolor = GColorWhite;
      handinnercolor = GColorDarkGray;
      hdotcolor = GColorLightGray;
      stepcolor = GColorWhite;
      stepdialcolor = GColorWhite;
      sdotcolor = GColorLightGray;
      markcolor = GColorLightGray;
      titlecolor = GColorWhite;
      subtitlecolor = GColorLightGray;
      break;
    case 1:   // light
      window_set_background_color(s_window, GColorLightGray);
      backcolor = GColorLightGray;
      handcolor = GColorDarkGray;
      handinnercolor = GColorWhite;
      hdotcolor = GColorWhite;
      stepcolor = GColorBlack;
      stepdialcolor = GColorBlack;
      sdotcolor = GColorWhite;
      markcolor = GColorWhite;
      titlecolor = GColorBlack;
      subtitlecolor = GColorWhite;
      break;
    case 2:
      window_set_background_color(s_window, GColorBlack);
      backcolor = GColorBlack;
      handcolor = GColorOrange;
      handinnercolor = GColorOrange;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorWhite;
      stepdialcolor = GColorOrange;
      sdotcolor = GColorDarkGray;
      markcolor = GColorWhite;
      titlecolor = GColorWhite;
      subtitlecolor = GColorOrange;
      break;
    case 3:
      window_set_background_color(s_window, GColorWhite);
      backcolor = GColorWhite;
      handcolor = GColorBlue;
      handinnercolor = GColorVeryLightBlue;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorBlack;
      stepdialcolor = GColorVeryLightBlue;
      sdotcolor = GColorDarkGray;
      markcolor = GColorDarkGray;
      titlecolor = GColorBlack;
      subtitlecolor = GColorVeryLightBlue;
      break;
    case 4:
      window_set_background_color(s_window, GColorCobaltBlue);
      backcolor = GColorCobaltBlue;
      handcolor = GColorWhite;
      handinnercolor = GColorDukeBlue;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorWhite;
      stepdialcolor = GColorWhite;
      sdotcolor = GColorDarkGray;
      markcolor = GColorDukeBlue;
      titlecolor = GColorWhite;
      subtitlecolor = GColorElectricBlue;
      break;
    case 5:
      window_set_background_color(s_window, GColorMelon);
      backcolor = GColorMelon;
      handcolor = GColorDarkGray;
      handinnercolor = GColorDarkCandyAppleRed;
      hdotcolor = GColorWhite;
      stepcolor = GColorDarkGray;
      stepdialcolor = GColorDarkGray;
      sdotcolor = GColorWhite;
      markcolor = GColorDarkCandyAppleRed;
      titlecolor = GColorDarkGray;
      subtitlecolor = GColorDarkGray;
      break;
    case 6:
      window_set_background_color(s_window, GColorBlack);
      backcolor = GColorBlack;
      handcolor = GColorWhite;
      handinnercolor = GColorWhite;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorWhite;
      stepdialcolor = GColorWhite;
      sdotcolor = GColorDarkGray;
      markcolor = GColorWhite;
      titlecolor = GColorWhite;
      subtitlecolor = GColorWhite;
      break;
    case 7:
      window_set_background_color(s_window, GColorWhite);
      backcolor = GColorWhite;
      handcolor = GColorBlack;
      handinnercolor = GColorBlack;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorBlack;
      stepdialcolor = GColorBlack;
      sdotcolor = GColorDarkGray;
      markcolor = GColorBlack;
      titlecolor = GColorBlack;
      subtitlecolor = GColorBlack;
      break;
    case 8:
      window_set_background_color(s_window, GColorChromeYellow);
      backcolor = GColorChromeYellow;
      handcolor = GColorDukeBlue;
      handinnercolor = GColorIcterine;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorOxfordBlue;
      stepdialcolor = GColorDukeBlue;
      sdotcolor = GColorDarkGray;
      markcolor = GColorOxfordBlue;
      titlecolor = GColorOxfordBlue;
      subtitlecolor = GColorDukeBlue;
      break;
    case 9:
      window_set_background_color(s_window, GColorWhite);
      backcolor = GColorWhite;
      handcolor = GColorDarkCandyAppleRed;
      handinnercolor = GColorFolly;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorBlack;
      stepdialcolor = GColorBlack;
      sdotcolor = GColorDarkGray;
      markcolor = GColorBlack;
      titlecolor = GColorBlack;
      subtitlecolor = GColorBlack;
      break;
    default:
      window_set_background_color(s_window, GColorBlack);
      backcolor = GColorBlack;
      handcolor = GColorWhite;
      hdotcolor = GColorDarkGray;
      stepcolor = GColorWhite;
      stepdialcolor = GColorOrange;
      sdotcolor = GColorDarkGray;
      markcolor = GColorLightGray;
      titlecolor = GColorWhite;
      subtitlecolor = GColorOrange;
  }
}

static void hands_update_proc(Layer *layer, GContext *ctx) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);

  int hour = t->tm_hour%12;
  int min = t->tm_min;
  int sec = t->tm_sec;
  int new_angle = 0;
  int day = t->tm_mday;
  GRect  bounds = layer_get_bounds(s_hands_layer);
  GPoint center = GPoint(bounds.size.w/2, bounds.size.h/2);

  // date
  char buf[10];
  snprintf(buf, sizeof(buf), "%d", day);

  // NEU FIX: Datum sitzt IM Side-Dial-Kreis (nicht daneben).
  // Im Original war Side-Dial-Center bei x=38, Datum bei x=29 → 9px links vom Center.
  // Wir behalten dieses Verhältnis bei.
  #if defined(PBL_PLATFORM_GABBRO) || defined(PBL_PLATFORM_EMERY)
    GFont date_font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
    int date_w = 24;
    int date_h = 24;
    int date_y_off = 18;
    int date_x = SIDE_DIAL_X - date_w/2;   // zentriert ueber Side-Dial-Center
  #else
    GFont date_font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
    int date_w = 18;
    int date_h = 18;
    int date_y_off = 12;
    int date_x = SIDE_DIAL_X - date_w/2;   // = 38 - 9 = 29, wie Original
  #endif

  // shadow first
  graphics_context_set_text_color(ctx, GColorLightGray);
  GRect text = GRect(date_x+1, center.y-date_y_off+1, date_w, date_h);
  graphics_draw_text(ctx, buf, date_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  
  // then the real numbers
  graphics_context_set_text_color(ctx, GColorBlack);
  text = GRect(date_x, center.y-date_y_off, date_w, date_h);
  graphics_draw_text(ctx, buf, date_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);  
  
  // hour  
  graphics_context_set_stroke_width(ctx, HOUR_HAND_WIDTH);
  graphics_context_set_fill_color(ctx, handcolor);
  graphics_context_set_stroke_color(ctx, handcolor);
  new_angle = (hour*30)+(min*5/10);
  gpath_rotate_to(hour_hand, DEG_TO_TRIGANGLE(new_angle));
  gpath_draw_outline(ctx, hour_hand); 
  gpath_draw_filled(ctx, hour_hand);
  
  // minute
  graphics_context_set_stroke_width(ctx, MIN_HAND_WIDTH);
  graphics_context_set_fill_color(ctx, handcolor);
  graphics_context_set_stroke_color(ctx, handcolor);
  
  if( showSecond == 1 ) {
    new_angle = (min*6)+(sec/10); 
  }
  else {
    new_angle = (min*6);
  }  
  
  gpath_rotate_to(minute_hand, DEG_TO_TRIGANGLE(new_angle));
  gpath_draw_outline(ctx, minute_hand);
  gpath_draw_filled(ctx, minute_hand);

  // dots in the middle
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_fill_color(ctx, handcolor);
  graphics_fill_circle(ctx, center, CENTER_DOT_OUTER);
  graphics_context_set_fill_color(ctx, hdotcolor);
  graphics_fill_circle(ctx, center, CENTER_DOT_INNER);
}

static void second_update_proc(Layer *layer, GContext *ctx) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);

  int sec = t->tm_sec;
  int new_angle = 0;
    
  GRect  bounds = layer_get_bounds(s_hands_layer);
  GPoint center = GPoint(bounds.size.w/2, bounds.size.h/2);

  graphics_context_set_antialiased(ctx, true);
  
  // second  
  graphics_context_set_stroke_width(ctx, SEC_HAND_WIDTH);  // NEU
  graphics_context_set_fill_color(ctx, stepdialcolor);
  graphics_context_set_stroke_color(ctx, stepdialcolor);
  new_angle = (sec*6);
  gpath_rotate_to(second_hand, DEG_TO_TRIGANGLE(new_angle));
  gpath_draw_outline(ctx, second_hand); 
  gpath_draw_filled(ctx, second_hand);

  // dots in the middle
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_fill_color(ctx, stepdialcolor);
  graphics_fill_circle(ctx, center, CENTER_DOT_OUTER-2);  // NEU
  graphics_context_set_fill_color(ctx, hdotcolor);
  graphics_fill_circle(ctx, center, CENTER_DOT_INNER-1);  // NEU
}

static void activity_update_proc(Layer *layer, GContext *ctx) {

  int actcount = 0;
  int compare  = 0;
  int new_angle = 0;
  
  // NEU: Layer-Center berechnen statt hardcoded GPoint(36,36)
  GRect lbounds = layer_get_bounds(layer);
  GPoint lcenter = GPoint(lbounds.size.w/2, lbounds.size.h/2);
    
  // activity dial
  HealthMetric metric;
  if( activityType == 0 ) { 
    metric = HealthMetricStepCount; 
    compare = dailySteps;
  }
  else if( activityType == 1 ) {
    metric = HealthMetricWalkedDistanceMeters; 
    compare = dailyDistance;
  }
  else { 
    metric = HealthMetricActiveSeconds; 
    compare = dailyMins*60;
  }
       
  // battery status
  int percent;
  BatteryChargeState battStats = battery_state_service_peek();
  percent = battStats.charge_percent;
  new_angle = percent * 360 / 100;
  graphics_context_set_stroke_width(ctx, 3);
  graphics_context_set_fill_color(ctx, handcolor);
  graphics_context_set_stroke_color(ctx, handcolor);
  gpath_rotate_to(battery_hand, DEG_TO_TRIGANGLE(new_angle));
  gpath_draw_outline(ctx, battery_hand); 
  gpath_draw_filled(ctx, battery_hand);  
  
  time_t start = time_start_of_today();
  time_t end = time(NULL);

  HealthServiceAccessibilityMask mask = health_service_metric_accessible(metric, start, end);
  if(mask & HealthServiceAccessibilityMaskAvailable) {
    actcount = (int)health_service_sum_today(metric);
  } 
  else {
    actcount = 0;
  }
  
  if( actcount < compare ) {
    new_angle = (float) ((actcount*100) / compare ) * 360 / 100;
  }
  else {
    new_angle = 360;
  }
  graphics_context_set_stroke_width(ctx, 3);
  graphics_context_set_fill_color(ctx, stepdialcolor);
  graphics_context_set_stroke_color(ctx, stepdialcolor);
  gpath_rotate_to(activity_hand, DEG_TO_TRIGANGLE(new_angle));
  gpath_draw_outline(ctx, activity_hand); 
  gpath_draw_filled(ctx, activity_hand);
  
  // dots in the middle - NEU: lcenter statt GPoint(36,36)
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_fill_color(ctx, stepdialcolor);
  graphics_fill_circle(ctx, lcenter, 4);
  graphics_context_set_fill_color(ctx, sdotcolor);
  graphics_fill_circle(ctx, lcenter, 2);
}

static void number_update_proc(Layer *layer, GContext *ctx) {  
  int actcount = 0;
  int compare  = 0;
  
  // NEU: Layer-Bounds verwenden statt hardcoded 72er-Werte
  GRect lbounds = layer_get_bounds(layer);
  int w = lbounds.size.w;
  
  HealthMetric metric;
  if( activityType == 0 ) { 
    metric = HealthMetricStepCount; 
    compare = dailySteps;
  }
  else if( activityType == 1 ) {
    metric = HealthMetricWalkedDistanceMeters; 
    compare = dailyDistance;
  }
  else { 
    metric = HealthMetricActiveSeconds; 
    compare = dailyMins*60;
  }

  time_t start = time_start_of_today();
  time_t end = time(NULL);

  HealthServiceAccessibilityMask mask = health_service_metric_accessible(metric, start, end);
  if(mask & HealthServiceAccessibilityMaskAvailable) {
    actcount = (int)health_service_sum_today(metric);
  } 
  else {
    actcount = 0;
  }
  
  if( indicator == 1 ) {
    if( actcount >= compare ) {
      GRect bitmap_bounds = gbitmap_get_bounds(flag);
      graphics_context_set_compositing_mode(ctx, GCompOpSet);
      // NEU: zentriert auf Layer-Breite statt fix x=28
      int flag_x = (w - bitmap_bounds.size.w) / 2;
      graphics_draw_bitmap_in_rect(ctx, flag, GRect(flag_x, 7, bitmap_bounds.size.w, bitmap_bounds.size.h));
    } 
  }

  // draw activity numbers
  if( activityType == 2 ) {
    actcount = actcount / 60;
  }
  
  char buf[10];
  if( activityType == 1 ) {
    if( actcount < 1000 ) {
      snprintf(buf, sizeof(buf), "%d", actcount);
    }  
    else {  
      snprintf( buf, sizeof(buf), "%0d.%0d%0d", actcount/1000, (actcount%1000)/100, (actcount%100)/10); 
    }  
  }
  else {
    snprintf(buf, sizeof(buf), "%d", actcount);
  }  


  // NEU: Schriftgrößen plattformabhängig
  #if defined(PBL_PLATFORM_GABBRO)
    GFont big_font   = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
    GFont small_font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
    int big_y = 28; int big_h = 50;
    int small_y = 65; int small_h = 24;
  #elif defined(PBL_PLATFORM_EMERY)
    GFont big_font   = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
    GFont small_font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
    int big_y = 20; int big_h = 42;
    int small_y = 56; int small_h = 22;
  #else
    GFont big_font   = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
    GFont small_font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
    int big_y = 16; int big_h = 36;
    int small_y = 45; int small_h = 36;
  #endif

  // shadow first
  graphics_context_set_text_color(ctx, GColorLightGray);
  GRect text = GRect(1, big_y+1, w, big_h);
  graphics_draw_text(ctx, buf, big_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  
  // then the real numbers
  graphics_context_set_text_color(ctx, GColorBlack);
  text = GRect(0, big_y, w, big_h);
  graphics_draw_text(ctx, buf, big_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);

  // unit of measure
  text = GRect(0, small_y, w, small_h);
  if( activityType == 0 ) {
    graphics_draw_text(ctx, "STEPS", small_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  }
  else if( activityType == 1 ) {
    if( actcount < 1000 ) {
      graphics_draw_text(ctx, "METERS", small_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    }
    else {
      graphics_draw_text(ctx, "KM", small_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    }  
  }
  else {  
    graphics_draw_text(ctx, "MINS", small_font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  }
  
  // check for bluetooth
  if( bluetooth == 1 ) {
    graphics_context_set_stroke_width(ctx, 1);
    // NEU: Bluetooth-Icons relativ zur Layer-Breite
    GPoint pos_left  = GPoint(w/2 - 16, 15);
    GPoint pos_right = GPoint(w/2 + 16, 15);
    graphics_context_set_fill_color(ctx, GColorCeleste);
    graphics_fill_circle(ctx, pos_left , 7);   
    graphics_fill_circle(ctx, pos_right, 7);   
    graphics_context_set_stroke_color(ctx, GColorBlack);
    if( connection_service_peek_pebble_app_connection() == false ) {
      gpath_move_to(bluetooth_sign, pos_right);
      gpath_draw_outline(ctx, bluetooth_sign); 
      graphics_draw_circle(ctx, pos_right, 6);
      graphics_draw_line(ctx, GPoint(pos_right.x+3, pos_right.y+3), GPoint(pos_right.x-3, pos_right.y-3));
      if( buzzer == 1 ) {
        static const uint32_t segments[] = { 200, 200, 100, 100, 100, 100, 100, 100, 200 };
        VibePattern pat = {
          .durations = segments,
          .num_segments = ARRAY_LENGTH(segments),
        };
        vibes_enqueue_custom_pattern(pat);
      }
    }
    else {
      gpath_move_to(bluetooth_sign, pos_left);
      gpath_draw_outline(ctx, bluetooth_sign); 
    }
  }
}

static void dot_update_proc(Layer *layer, GContext *ctx) {

  int32_t inner_pos, outer_pos;
  GRect  rootbounds = layer_get_bounds(s_window_root);  // NEU FIX: zurueck zu rootbounds
  GRect  bounds = layer_get_bounds(s_hands_layer);
  GPoint center = GPoint(bounds.size.w/2, bounds.size.h/2);
  GPoint inner, outer;
  GRect text;
  GFont font;
  int32_t angle;
  int i;
  
  // Draw the minute tick marks
  graphics_context_set_fill_color(ctx, markcolor);  
  graphics_context_set_stroke_color(ctx, markcolor);
  
  // NEU FIX: Original-Logik wiederhergestellt
  inner_pos = (rootbounds.size.h/2) - 10;
  #if defined(PBL_PLATFORM_BASALT)
    inner_pos = (rootbounds.size.h/2) - 20;
  #endif   
  #if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_FLINT) || defined(PBL_PLATFORM_APLITE)
    inner_pos = (rootbounds.size.h/2) - 20;
  #endif  
  #if defined(PBL_PLATFORM_EMERY)
    inner_pos = (bounds.size.w/2) - MIN_TICK_INSET;  // bezieht sich auf Hands-Layer = volle Hoehe
  #endif  
  #if defined(PBL_PLATFORM_GABBRO)
    inner_pos = (bounds.size.h/2) - MIN_TICK_INSET;
  #endif

  outer_pos = rootbounds.size.w;  // NEU FIX: zurueck zu rootbounds (wie Original)
  #if defined(PBL_PLATFORM_EMERY)
    // NEU FIX: Emery rechteckig, Tick-Marks bis in die Ecken
    // Diagonale = sqrt(200^2 + 228^2) / 2 ≈ 152, also reicht 200 als outer dicke
    outer_pos = bounds.size.w + 50;
  #endif
  #if defined(PBL_PLATFORM_GABBRO)
    outer_pos = bounds.size.w;
  #endif
  
  graphics_context_set_stroke_width(ctx, MIN_TICK_WIDTH);
  for (i=0; i<61; i+=1) {
    angle = DEG_TO_TRIGANGLE(i*6);
    inner.y = (int16_t)(-cos_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.y;
    inner.x = (int16_t)(sin_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.x;
    outer.y = (int16_t)(-cos_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.y;
    outer.x = (int16_t)(sin_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.x;
    graphics_draw_line(ctx, inner, outer);
  }  
  
  // Eckige Plattformen: Innenbereich ueberzeichnen (Original-Werte!)
  #if defined(PBL_PLATFORM_BASALT)
    graphics_context_set_fill_color(ctx, backcolor);
    graphics_fill_rect(ctx, GRect((180-144)/2+10,(180-168)/2+10,124,148), 0, GCornerNone);
  #endif   
  #if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_FLINT) || defined(PBL_PLATFORM_APLITE)
    graphics_context_set_fill_color(ctx, backcolor);
    graphics_fill_rect(ctx, GRect((180-144)/2+10,(180-168)/2+10,124,148), 0, GCornerNone);
  #endif   
  // NEU: Emery (200x228) - inneres Rechteck wie bei Basalt/Diorite, skaliert
  // Original: 124x148 in 180x180 (= 69%/82% der Display-Maße), Inset 10/6
  // Bei 200x228: ~138x187 mit Inset ~13/13
  #if defined(PBL_PLATFORM_EMERY)
    graphics_context_set_fill_color(ctx, backcolor);
    graphics_fill_rect(ctx, GRect(13, 13, bounds.size.w-26, bounds.size.h-26), 0, GCornerNone);
  #endif
    
  // Draw the hour tick marks
  graphics_context_set_fill_color(ctx, markcolor);  
  graphics_context_set_stroke_color(ctx, markcolor);
  inner_pos = (rootbounds.size.h/2) - 18;
  outer_pos = rootbounds.size.h;
  #if defined(PBL_PLATFORM_EMERY)
    inner_pos = (bounds.size.w/2) - HOUR_TICK_INSET;
    outer_pos = bounds.size.h + 50;  // bis in die Ecken
  #endif  
  #if defined(PBL_PLATFORM_GABBRO)
    inner_pos = (bounds.size.h/2) - HOUR_TICK_INSET;
    outer_pos = bounds.size.h;
  #endif
  
  graphics_context_set_stroke_width(ctx, HOUR_TICK_WIDTH);
  for (i=0; i<61; i+=5) {
    angle = DEG_TO_TRIGANGLE(i*6);
    inner.y = (int16_t)(-cos_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.y;
    inner.x = (int16_t)(sin_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.x;
    outer.y = (int16_t)(-cos_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.y;
    outer.x = (int16_t)(sin_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.x;
    graphics_draw_line(ctx, inner, outer);
  }
  
  // top display
  graphics_context_set_stroke_width(ctx, 1); 
  graphics_context_set_fill_color(ctx, backcolor);
  graphics_context_set_stroke_color(ctx, backcolor);
  graphics_fill_circle(ctx, GPoint(center.x, center.y-TOP_DIAL_OFFSET), TOP_DIAL_RADIUS+2);
  graphics_context_set_fill_color(ctx, GColorCeleste);
  graphics_context_set_stroke_color(ctx, GColorCeleste);
  graphics_fill_circle(ctx, GPoint(center.x, center.y-TOP_DIAL_OFFSET), TOP_DIAL_RADIUS);

  // top display rim
  graphics_context_set_stroke_width(ctx, 3); 
  graphics_context_set_fill_color(ctx, GColorLightGray);  
  graphics_context_set_stroke_color(ctx, GColorLightGray);
  #if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_APLITE) || defined(PBL_PLATFORM_FLINT)
    graphics_context_set_fill_color(ctx, GColorBlack);  
    graphics_context_set_stroke_color(ctx, GColorBlack);
  #endif
  graphics_draw_circle(ctx, GPoint(center.x, center.y-TOP_DIAL_OFFSET), TOP_DIAL_RADIUS);
  graphics_context_set_stroke_width(ctx, 1); 
  
  // side display
  graphics_context_set_fill_color(ctx, backcolor);
  graphics_context_set_stroke_color(ctx, backcolor);
  graphics_fill_circle(ctx, GPoint(SIDE_DIAL_X, center.y), SIDE_DIAL_RADIUS+2);
  graphics_context_set_fill_color(ctx, GColorCeleste);
  graphics_context_set_stroke_color(ctx, GColorCeleste);
  graphics_fill_circle(ctx, GPoint(SIDE_DIAL_X, center.y), SIDE_DIAL_RADIUS);
  
  // side display rim
  graphics_context_set_stroke_width(ctx, 3); 
  graphics_context_set_fill_color(ctx, GColorLightGray);  
  graphics_context_set_stroke_color(ctx, GColorLightGray);
  #if defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_APLITE) || defined(PBL_PLATFORM_FLINT)
    graphics_context_set_fill_color(ctx, GColorBlack);  
    graphics_context_set_stroke_color(ctx, GColorBlack);
  #endif
  graphics_draw_circle(ctx, GPoint(SIDE_DIAL_X, center.y), SIDE_DIAL_RADIUS);
  graphics_context_set_stroke_width(ctx, 1); 
  
  // bottom circle - clear field
  graphics_context_set_fill_color(ctx, backcolor);  
  graphics_context_set_stroke_color(ctx, backcolor);
  graphics_fill_circle(ctx, GPoint(center.x, center.y+BOT_DIAL_OFFSET), TOP_DIAL_RADIUS+2);
  
  // percentage marks
  graphics_context_set_fill_color(ctx, stepcolor);  
  graphics_context_set_stroke_color(ctx, stepcolor);
  outer_pos = TOP_DIAL_RADIUS + 1;
  for (i=0; i<361; i+=360/50) {
    inner_pos = (TOP_DIAL_RADIUS - 1) - i/36;
    angle = DEG_TO_TRIGANGLE(i);
    inner.y = (int16_t)(-cos_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.y+BOT_DIAL_OFFSET;
    inner.x = (int16_t)(sin_lookup(angle) * (int32_t)inner_pos / TRIG_MAX_RATIO) + center.x;
    outer.y = (int16_t)(-cos_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.y+BOT_DIAL_OFFSET;
    outer.x = (int16_t)(sin_lookup(angle) * (int32_t)outer_pos / TRIG_MAX_RATIO) + center.x;
    graphics_draw_line(ctx, inner, outer);
  } 
  
  // NEU FIX: 100% knapp ueber Bottom-Dial-Center (so wie Original)
  // Original: text bei center.y+21, Bottom-Dial-Center bei center.y+41 → 20px ueber Dial-Center
  graphics_context_set_text_color(ctx, stepcolor);
  #if defined(PBL_PLATFORM_GABBRO)
    font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
    text = GRect(center.x-20, center.y+BOT_DIAL_OFFSET-28, 40, 16);
  #elif defined(PBL_PLATFORM_EMERY)
    font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
    text = GRect(center.x-20, center.y+BOT_DIAL_OFFSET-25, 40, 16);
  #else
    font = fonts_get_system_font(FONT_KEY_GOTHIC_09);
    text = GRect(center.x-15, center.y+BOT_DIAL_OFFSET-20, 30, 12);
  #endif
  graphics_draw_text(ctx, "100%", font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);

  // NEU FIX: "Tuuckuu" - rechts vom Center, wie Original 15px Offset
  // Original: GRect(center.x+15, center.y-10, 50, 20) → Text-Mitte bei center.x+40
  // Bei groesseren Plattformen entsprechend mehr Offset
  graphics_context_set_text_color(ctx, titlecolor);
  #if defined(PBL_PLATFORM_GABBRO)
    font = fonts_get_system_font(FONT_KEY_GOTHIC_18);
    text = GRect(center.x+22, center.y-12, 70, 24);
  #elif defined(PBL_PLATFORM_EMERY)
    font = fonts_get_system_font(FONT_KEY_GOTHIC_18);
    text = GRect(center.x+19, center.y-12, 60, 22);
  #else
    font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
    text = GRect(center.x+15, center.y-10, 50, 20);
  #endif
  graphics_draw_text(ctx, "Tuuckuu", font, text, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  
  // KEIN graphics_fill_radial mehr fuer Emery - rechteckig bleibt rechteckig
}

static void handle_minute_tick(struct tm *tick_time, TimeUnits units_changed) {
  layer_mark_dirty(s_activity_layer);
  layer_mark_dirty(s_hands_layer);
}

static void handle_second_tick(struct tm *tick_time, TimeUnits units_changed) {
  layer_mark_dirty(s_activity_layer);
  layer_mark_dirty(s_hands_layer);
  layer_mark_dirty(s_second_layer);
}

static void secs_handler( void ) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if( showSecond == 1 ) {
    tick_timer_service_unsubscribe();
    tick_timer_service_subscribe(SECOND_UNIT, handle_second_tick);
    layer_set_hidden(s_second_layer, false);
    handle_second_tick(t, SECOND_UNIT);
  } else {
    tick_timer_service_unsubscribe();
    tick_timer_service_subscribe(MINUTE_UNIT, handle_minute_tick);
    layer_set_hidden(s_second_layer, true);
    handle_minute_tick(t, MINUTE_UNIT);
  }        
}

static void app_focus_changing(bool focusing) {
  if (focusing) {
    layer_set_hidden(s_window_root, true); 
  }
}

static void app_focus_changed(bool focused) {
  if (focused) {
    layer_set_hidden(s_window_root, false); 
    layer_mark_dirty(s_window_root);
  }
}

static void window_load(Window *window) {
  
  s_window_root = window_get_root_layer(s_window);
  GRect  bounds = layer_get_bounds(s_window_root);
  GPoint center = GPoint(bounds.size.w/2, bounds.size.h/2); 
  
  if( persist_exists(NUM_STEPS_KEY))     { dailySteps      = persist_read_int(NUM_STEPS_KEY); }
  else                                   { dailySteps      = NUM_STEPS; }  
  if( persist_exists(NUM_STYLE_KEY))     { colorStyle      = persist_read_int(NUM_STYLE_KEY); }
  else                                   { colorStyle      = NUM_STYLE; }  
  if( persist_exists(NUM_TIME_KEY))      { dailyMins       = persist_read_int(NUM_TIME_KEY);  }
  else                                   { dailyMins       = NUM_TIME; }  
  if( persist_exists(NUM_ACT_KEY))       { activityType    = persist_read_int(NUM_ACT_KEY); }
  else                                   { activityType    = NUM_ACT; }
  if( persist_exists(NUM_SECOND_KEY))    { showSecond      = persist_read_int(NUM_SECOND_KEY); }
  else                                   { showSecond      = NUM_SECOND; }
  if( persist_exists(NUM_INDICATOR_KEY)) { indicator       = persist_read_int(NUM_INDICATOR_KEY); }
  else                                   { indicator       = NUM_INDICATOR; }
  if( persist_exists(NUM_BLUETOOTH_KEY)) { bluetooth       = persist_read_int(NUM_BLUETOOTH_KEY); }
  else                                   { bluetooth       = NUM_BLUETOOTH; }
  if( persist_exists(NUM_BUZZER_KEY))    { buzzer          = persist_read_int(NUM_BUZZER_KEY); }
  else                                   { buzzer          = NUM_BUZZER; }
  if( persist_exists(NUM_DISTANCE_KEY))  { dailyDistance   = persist_read_int(NUM_DISTANCE_KEY); }
  else                                   { dailyDistance   = NUM_DISTANCE; }  

  persist_write_int(NUM_STEPS_KEY, dailySteps);
  persist_write_int(NUM_STYLE_KEY, colorStyle );
  persist_write_int(NUM_TIME_KEY, dailyMins );
  persist_write_int(NUM_ACT_KEY, activityType );
  persist_write_int(NUM_SECOND_KEY, showSecond );  
  persist_write_int(NUM_INDICATOR_KEY, indicator );  
  persist_write_int(NUM_BLUETOOTH_KEY, bluetooth );  
  persist_write_int(NUM_BUZZER_KEY, buzzer );  
  persist_write_int(NUM_DISTANCE_KEY, dailyDistance);
  
  setColors(colorStyle);  
  window_set_background_color(s_window, backcolor);
  s_window_root = window_get_root_layer(s_window);

  // NEU: Layer-Größe plattformabhängig.
  // Für eckige Plattformen (Basalt/Diorite/Aplite) bleibt der zentrierte
  // 180er-Bereich als Maske. Chalk = full bounds (180x180 sowieso).
  // Emery und Gabbro = full bounds (skaliertes Layout).
  GRect dial_rect;
  #if defined(PBL_PLATFORM_BASALT) || defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_APLITE) || defined(PBL_PLATFORM_FLINT)
    dial_rect = GRect((bounds.size.w-180)/2, (bounds.size.h-180)/2, 180, 180);
  #else
    dial_rect = bounds;  // Chalk, Emery, Gabbro nutzen den vollen Bereich
  #endif

  s_dot_layer = layer_create(dial_rect);
  layer_add_child(s_window_root, s_dot_layer);
  layer_set_update_proc(s_dot_layer, dot_update_proc);

  // NEU: Activity-Komplikation (untere Mitte) skaliert
  s_activity_layer = layer_create(GRect(center.x-COMP_SIZE_TOP/2, center.y+5, COMP_SIZE_TOP, COMP_SIZE_TOP));
  layer_add_child(s_window_root, s_activity_layer);
  layer_set_update_proc(s_activity_layer, activity_update_proc);

  // NEU: Number-Komplikation (obere Mitte) skaliert
  s_number_layer = layer_create(GRect(center.x-COMP_SIZE_TOP/2, center.y-COMP_SIZE_TOP-5, COMP_SIZE_TOP, COMP_SIZE_TOP));
  layer_add_child(s_window_root, s_number_layer);
  layer_set_update_proc(s_number_layer, number_update_proc);
  
  s_hands_layer = layer_create(dial_rect);
  layer_add_child(s_window_root, s_hands_layer);
  layer_set_update_proc(s_hands_layer, hands_update_proc);

  s_second_layer = layer_create(dial_rect);
  layer_add_child(s_window_root, s_second_layer);
  layer_set_update_proc(s_second_layer, second_update_proc);

  flag = gbitmap_create_with_resource(RESOURCE_ID_FLAG);
  
  app_focus_service_subscribe_handlers((AppFocusHandlers){
    .did_focus = app_focus_changed,
    .will_focus = app_focus_changing
  });
  
  secs_handler();
}

static void window_unload(Window *window) {
}

static void in_received_handler(DictionaryIterator *iter, void *context) {
  // ... (UNVERÄNDERT - Original)
  Tuple *steps_conf = dict_find(iter, MESSAGE_KEY_steps);
  if( steps_conf ) { 
    char buf[30];
    strcpy( buf, steps_conf->value->cstring);
    dailySteps = atoi( buf );
    persist_write_int(NUM_STEPS_KEY, dailySteps);
    layer_mark_dirty( s_hands_layer );
  }

  Tuple *distance_conf = dict_find(iter, MESSAGE_KEY_distance);
  if( distance_conf ) { 
    char buf[30];
    strcpy( buf, distance_conf->value->cstring);
    dailyDistance = atoi( buf );
    persist_write_int(NUM_DISTANCE_KEY, dailyDistance);
    layer_mark_dirty( s_hands_layer );
  }
  
  Tuple *minutes_conf = dict_find(iter, MESSAGE_KEY_minutes);
  if( minutes_conf ) { 
    char buf[30];
    strcpy( buf, minutes_conf->value->cstring);
    dailyMins = atoi( buf );
    persist_write_int(NUM_TIME_KEY, dailyMins);
    layer_mark_dirty( s_hands_layer );
  }  
  
  Tuple *activity_conf = dict_find(iter, MESSAGE_KEY_activity);
  if( activity_conf ) { 
    char buf[10];
    strcpy( buf, activity_conf->value->cstring);
    activityType = atoi( buf );
    persist_write_int(NUM_ACT_KEY, activityType);
    layer_mark_dirty( s_hands_layer );
  }

  Tuple *style_conf = dict_find(iter, MESSAGE_KEY_style);
  if( style_conf ) { 
    char buf[10];
    strcpy( buf, style_conf->value->cstring);
    colorStyle = atoi(buf);
    persist_write_int(NUM_STYLE_KEY, colorStyle );
    setColors(colorStyle);
    layer_mark_dirty( s_hands_layer );
    layer_mark_dirty( s_dot_layer );
  }
  
  Tuple *seconds_conf = dict_find(iter, MESSAGE_KEY_seconds);
  if( seconds_conf ) { 
    showSecond = seconds_conf->value->int32;
    persist_write_int(NUM_SECOND_KEY, showSecond );
    secs_handler();
  }  

  Tuple *indicator_conf = dict_find(iter, MESSAGE_KEY_indicator);
  if( indicator_conf ) { 
    indicator = indicator_conf->value->int32;
    persist_write_int(NUM_INDICATOR_KEY, indicator );
    layer_mark_dirty( s_number_layer );
  }    

  Tuple *bluetooth_conf = dict_find(iter, MESSAGE_KEY_bluetooth);
  if( bluetooth_conf ) { 
    bluetooth = bluetooth_conf->value->int32;
    persist_write_int(NUM_BLUETOOTH_KEY, bluetooth );
    layer_mark_dirty( s_number_layer );
  }      
  
  Tuple *buzzer_conf = dict_find(iter, MESSAGE_KEY_buzzer);
  if( buzzer_conf ) { 
    buzzer = buzzer_conf->value->int32;
    persist_write_int(NUM_BUZZER_KEY, buzzer );
  }
}

void handle_init(void) {
  
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  
  app_message_register_inbox_received(in_received_handler);
  app_message_open(512, 512);
  window_stack_push(s_window, true); 
  
  // init hand paths - NEU: Gabbro & Emery ergänzt, eigene GPath-Sets
  #if defined(PBL_PLATFORM_BASALT)
    minute_hand = gpath_create(&MINUTE_HAND_BASALT);
    hour_hand   = gpath_create(&HOUR_HAND_BASALT);
    second_hand = gpath_create(&MINUTE_HAND_BASALT);
    activity_hand = gpath_create(&ACTIVITY_HAND);
    battery_hand  = gpath_create(&BATTERY_HAND);
  #elif defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_APLITE) || defined(PBL_PLATFORM_FLINT)
    minute_hand = gpath_create(&MINUTE_HAND_BASALT);
    hour_hand   = gpath_create(&HOUR_HAND_BASALT);
    second_hand = gpath_create(&MINUTE_HAND_BASALT);
    activity_hand = gpath_create(&ACTIVITY_HAND);
    battery_hand  = gpath_create(&BATTERY_HAND);
  #elif defined(PBL_PLATFORM_CHALK)
    minute_hand = gpath_create(&MINUTE_HAND);
    hour_hand   = gpath_create(&HOUR_HAND);
    second_hand = gpath_create(&MINUTE_HAND);
    activity_hand = gpath_create(&ACTIVITY_HAND);
    battery_hand  = gpath_create(&BATTERY_HAND);
  #elif defined(PBL_PLATFORM_EMERY)
    minute_hand = gpath_create(&MINUTE_HAND_EMERY);
    hour_hand   = gpath_create(&HOUR_HAND_EMERY);
    second_hand = gpath_create(&MINUTE_HAND_EMERY);
    activity_hand = gpath_create(&ACTIVITY_HAND_EMERY);
    battery_hand  = gpath_create(&BATTERY_HAND_EMERY);
  #elif defined(PBL_PLATFORM_GABBRO)
    minute_hand = gpath_create(&MINUTE_HAND_GABBRO);
    hour_hand   = gpath_create(&HOUR_HAND_GABBRO);
    second_hand = gpath_create(&MINUTE_HAND_GABBRO);
    activity_hand = gpath_create(&ACTIVITY_HAND_GABBRO);
    battery_hand  = gpath_create(&BATTERY_HAND_GABBRO);
  #else
    minute_hand = gpath_create(&MINUTE_HAND);
    hour_hand   = gpath_create(&HOUR_HAND);
    second_hand = gpath_create(&MINUTE_HAND);
    activity_hand = gpath_create(&ACTIVITY_HAND);
    battery_hand  = gpath_create(&BATTERY_HAND);
  #endif
  
  bluetooth_sign = gpath_create(&BLUETOOTH_SIGN);
  
  // NEU: Hands-Center dynamisch aus dem Display ableiten statt GPoint(90,90)
  GPoint hands_center;
  #if defined(PBL_PLATFORM_BASALT) || defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_APLITE) || defined(PBL_PLATFORM_FLINT)
    // Diese nutzen das zentrierte 180er-Layer, also dort Center = 90,90
    hands_center = GPoint(90, 90);
  #else
    // Chalk/Emery/Gabbro: Layer ist so groß wie das Display
    Layer *root = window_get_root_layer(s_window);
    GRect rb = layer_get_bounds(root);
    hands_center = GPoint(rb.size.w/2, rb.size.h/2);
  #endif
  
  gpath_move_to(minute_hand, hands_center);
  gpath_move_to(hour_hand, hands_center);
  gpath_move_to(second_hand, hands_center);
  
  // NEU: Komplikations-Hands-Center = Mitte des Komplikations-Layers (COMP_SIZE_TOP/2)
  GPoint comp_center = GPoint(COMP_SIZE_TOP/2, COMP_SIZE_TOP/2);
  gpath_move_to(activity_hand, comp_center);
  gpath_move_to(battery_hand,  comp_center);
}

void handle_deinit(void) {

  persist_write_int(NUM_STEPS_KEY, dailySteps);
  persist_write_int(NUM_STYLE_KEY, colorStyle);
  persist_write_int(NUM_TIME_KEY, dailyMins);
  persist_write_int(NUM_ACT_KEY, activityType);
  persist_write_int(NUM_SECOND_KEY, showSecond);
  persist_write_int(NUM_INDICATOR_KEY, indicator);
  persist_write_int(NUM_BLUETOOTH_KEY, bluetooth);
  persist_write_int(NUM_BUZZER_KEY, buzzer);
  persist_write_int(NUM_DISTANCE_KEY, dailyDistance);
  layer_destroy(s_hands_layer);
  layer_destroy(s_second_layer);
  layer_destroy(s_activity_layer);
  layer_destroy(s_number_layer);
  layer_destroy(s_dot_layer);
  gpath_destroy(second_hand);
  gpath_destroy(minute_hand);
  gpath_destroy(hour_hand);
  gpath_destroy(activity_hand);
  gpath_destroy(battery_hand);
  gpath_destroy(bluetooth_sign);
  app_focus_service_unsubscribe();
  tick_timer_service_unsubscribe();
  gbitmap_destroy(flag);
  window_destroy(s_window);
}

int main(void) {
  handle_init();
  app_event_loop();
  handle_deinit();
}