#include <pebble.h>

#define SLOTS 48
#define SETTINGS_KEY 1

static int max_int(int a, int b) { return a > b ? a : b; }
static int min_int(int a, int b) { return a < b ? a : b; }

typedef struct {
  int32_t layout, date, invert;
  int32_t background, text, elapsed, current, remaining;
} Settings;

static Settings settings = {0, 0, 0, 0x000000, 0xffffff, 0x55aaaa, 0xffaa00, 0x555555};
static Window *window;
static struct tm now;

static GColor background(void) {
  return PBL_IF_COLOR_ELSE(GColorFromHEX(settings.background),
                           settings.invert ? GColorWhite : GColorBlack);
}

static GColor foreground(void) {
  return PBL_IF_COLOR_ELSE(GColorFromHEX(settings.text),
                           settings.invert ? GColorBlack : GColorWhite);
}

static void label(GContext *ctx, const char *value, GFont font, int x, int y, int width,
                  int height, GTextAlignment align) {
  graphics_context_set_text_color(ctx, foreground());
  graphics_draw_text(ctx, value, font, GRect(x, y, width, height),
                     GTextOverflowModeTrailingEllipsis, align, NULL);
}

static void segment(GContext *ctx, GRect box, int index, int minutes, bool vertical) {
  const int slot = minutes / 30;
  const int partial = minutes % 30;
  if (PBL_IF_COLOR_ELSE(true, false)) {
    graphics_context_set_fill_color(ctx, GColorFromHEX(index < slot ? settings.elapsed :
                                                          index == slot ? settings.current : settings.remaining));
    if (index == slot) {
      // The current interval has a persistent marker and fills as its minutes pass.
      graphics_fill_rect(ctx, box, 0, GCornerNone);
      GRect mark = box;
      if (vertical) {
        mark.origin.x += max_int(2, box.size.w * partial / 30);
        mark.size.w = box.origin.x + box.size.w - mark.origin.x;
      } else {
        mark.origin.y += max_int(2, box.size.h * partial / 30);
        mark.size.h = box.origin.y + box.size.h - mark.origin.y;
      }
      graphics_context_set_fill_color(ctx, GColorFromHEX(settings.remaining));
      if (mark.size.w > 0 && mark.size.h > 0) graphics_fill_rect(ctx, mark, 0, GCornerNone);
      return;
    }
    graphics_fill_rect(ctx, box, 0, GCornerNone);
    return;
  }
  graphics_context_set_stroke_color(ctx, foreground());
  graphics_context_set_fill_color(ctx, foreground());
  if (index < slot) {
    graphics_fill_rect(ctx, box, 0, GCornerNone);
  } else if (index == slot) {
    graphics_draw_rect(ctx, box);
    if (vertical) {
      box.size.w = max_int(1, box.size.w * partial / 30);
    } else {
      box.size.h = max_int(1, box.size.h * partial / 30);
    }
    graphics_fill_rect(ctx, box, 0, GCornerNone);
  } else if (vertical) {
    graphics_draw_pixel(ctx, GPoint(box.origin.x + box.size.w / 2, box.origin.y));
  } else {
    graphics_draw_pixel(ctx, GPoint(box.origin.x, box.origin.y + box.size.h / 2));
  }
}

static void time_string(char *out, size_t size) {
  if (clock_is_24h_style()) {
    strftime(out, size, "%H:%M", &now);
  } else {
    snprintf(out, size, "%d:%02d", (now.tm_hour + 11) % 12 + 1, now.tm_min);
  }
}

static void draw(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int w = bounds.size.w, h = bounds.size.h;
  int minutes = now.tm_hour * 60 + now.tm_min;
  int left = PBL_IF_ROUND_ELSE(w / 8, 4);
  int span = w - 2 * left;
  GFont small = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  GFont medium = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  GFont large = fonts_get_system_font(w >= 180 ? FONT_KEY_BITHAM_42_BOLD : FONT_KEY_BITHAM_34_MEDIUM_NUMBERS);
  char time_text[8], date_text[16] = "", detail[24];
  time_string(time_text, sizeof(time_text));
  if (settings.date > 0) {
    const char *formats[] = {"", "%Y-%m-%d", "%m/%d/%Y", "%d/%m/%Y"};
    strftime(date_text, sizeof(date_text), formats[settings.date], &now);
  }
  graphics_context_set_fill_color(ctx, background());
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  if (settings.layout == 0) {
    label(ctx, date_text, small, 0, h / 6, w, 18, GTextAlignmentCenter);
    label(ctx, time_text, large, 0, h / 4, w, 52, GTextAlignmentCenter);
    int y = h * 55 / 100, height = h / 8;
    for (int i = 0; i < SLOTS; i++) {
      int x = left + i * span / SLOTS;
      int end = left + (i + 1) * span / SLOTS;
      segment(ctx, GRect(x, y, end - x - 1, height), i, minutes, false);
    }
    const char *ticks[] = {"00", "06", "12", "18", "24"};
    for (int i = 0; i < 5; i++) {
      int x = left + i * span / 4;
      x = min_int(w - 10, max_int(10, x));
      label(ctx, ticks[i], small, x - 10, y + height + 4, 20, 17, GTextAlignmentCenter);
    }
    snprintf(detail, sizeof(detail), "%d%% elapsed", minutes * 100 / 1440);
    label(ctx, detail, medium, 0, h * 79 / 100, w, 22, GTextAlignmentCenter);
  } else if (settings.layout == 1) {
    label(ctx, time_text, medium, 0, PBL_IF_ROUND_ELSE(h / 11, 3), w, 24, GTextAlignmentCenter);
    label(ctx, date_text, small, 0, PBL_IF_ROUND_ELSE(h / 11 + 20, 24), w, 18, GTextAlignmentCenter);
    int top = PBL_IF_ROUND_ELSE(h / 11 + 40, 43);
    int row_height = (h - top - PBL_IF_ROUND_ELSE(h / 9, 7)) / 4;
    int side = PBL_IF_ROUND_ELSE(w / 5, 10);
    int row_span = w - side * 2;
    for (int row = 0; row < 4; row++) {
      int y = top + row * row_height;
      snprintf(detail, sizeof(detail), "%02d", row * 6);
      label(ctx, detail, small, side, y, 22, 16, GTextAlignmentLeft);
      snprintf(detail, sizeof(detail), "%02d", (row + 1) * 6);
      label(ctx, detail, small, w - side - 22, y, 22, 16, GTextAlignmentRight);
      for (int j = 0; j < 12; j++) {
        int x = side + j * row_span / 12;
        int end = side + (j + 1) * row_span / 12;
        segment(ctx, GRect(x, y + 16, end - x - 2, row_height - 17),
                row * 12 + j, minutes, false);
      }
    }
  } else {
    int x = PBL_IF_ROUND_ELSE(w / 4, w / 5);
    int top = PBL_IF_ROUND_ELSE(h / 6, 12);
    int bottom = h - top - 10;
    int rail_width = w / 12;
    for (int i = 0; i < SLOTS; i++) {
      int y = top + i * (bottom - top) / SLOTS;
      int end = top + (i + 1) * (bottom - top) / SLOTS;
      segment(ctx, GRect(x, y, rail_width, end - y - 1), i, minutes, true);
    }
    for (int i = 0; i < 5; i++) {
      int y = top + i * (bottom - top) / 4;
      snprintf(detail, sizeof(detail), "%02d", i * 6);
      label(ctx, detail, small, x - 26, y - 8, 22, 16, GTextAlignmentRight);
    }
    int panel = x + rail_width + 10;
    int usable = w - panel - PBL_IF_ROUND_ELSE(w / 9, 4);
    label(ctx, date_text, small, panel, h / 4, usable, 18, GTextAlignmentLeft);
    label(ctx, time_text, w >= 200 ? fonts_get_system_font(FONT_KEY_BITHAM_34_MEDIUM_NUMBERS) :
                                    fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
          panel, h / 3, usable, 44, GTextAlignmentLeft);
    int remaining = 1440 - minutes;
    snprintf(detail, sizeof(detail), "%dh %02dm", remaining / 60, remaining % 60);
    label(ctx, detail, medium, panel, h * 58 / 100, usable, 24, GTextAlignmentLeft);
    label(ctx, "left today", small, panel, h * 58 / 100 + 21, usable, 18, GTextAlignmentLeft);
  }
}

static void on_tick(struct tm *current, TimeUnits units) {
  (void)units;
  now = *current;
  layer_mark_dirty(window_get_root_layer(window));
}

static void read_value(DictionaryIterator *iter, uint32_t key, int32_t *field, int32_t max) {
  Tuple *item = dict_find(iter, key);
  if (item && (item->type == TUPLE_INT || item->type == TUPLE_UINT)) {
    int32_t v;
    switch (item->length) {
      case 1: v = item->type == TUPLE_UINT ? item->value->uint8 : item->value->int8; break;
      case 2: v = item->type == TUPLE_UINT ? item->value->uint16 : item->value->int16; break;
      case 4: v = item->value->int32; break;
      default: return;
    }
    if (v >= 0 && v <= max) *field = v;
  }
}

static void inbox(DictionaryIterator *iter, void *context) {
  (void)context;
  read_value(iter, MESSAGE_KEY_LAYOUT, &settings.layout, 2);
  read_value(iter, MESSAGE_KEY_DATE, &settings.date, 3);
  read_value(iter, MESSAGE_KEY_INVERT, &settings.invert, 1);
  read_value(iter, MESSAGE_KEY_BACKGROUND, &settings.background, 0xffffff);
  read_value(iter, MESSAGE_KEY_TEXT, &settings.text, 0xffffff);
  read_value(iter, MESSAGE_KEY_ELAPSED, &settings.elapsed, 0xffffff);
  read_value(iter, MESSAGE_KEY_CURRENT, &settings.current, 0xffffff);
  read_value(iter, MESSAGE_KEY_REMAINING, &settings.remaining, 0xffffff);
  persist_write_data(SETTINGS_KEY, &settings, sizeof(settings));
  layer_mark_dirty(window_get_root_layer(window));
}

int main(void) {
  if (persist_get_size(SETTINGS_KEY) == sizeof(settings)) {
    persist_read_data(SETTINGS_KEY, &settings, sizeof(settings));
  }
  time_t stamp = time(NULL);
  now = *localtime(&stamp);
  window = window_create();
  layer_set_update_proc(window_get_root_layer(window), draw);
  window_stack_push(window, true);
  tick_timer_service_subscribe(MINUTE_UNIT, on_tick);
  app_message_register_inbox_received(inbox);
  app_message_open(256, 64);
  app_event_loop();
  tick_timer_service_unsubscribe();
  window_destroy(window);
}
