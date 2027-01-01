#include "ui.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "pixels_ble.h"
#include "power.h"
#include "preferences.h"
#include "status_led.h"
#include "theme.h"
#include "web_server.h"

namespace app {
namespace {

// Theme colour roles; see theme.h. Macros so existing call sites keep the
// constant-like names while following the active theme.
#define kBackground (CurrentTheme().background)
#define kPanel (CurrentTheme().panel)
#define kText (CurrentTheme().text)
#define kOnAccent (CurrentTheme().on_accent)
#define kMuted (CurrentTheme().muted)
#define kDimmed (CurrentTheme().dimmed)
#define kAccent (CurrentTheme().accent)
#define kAccentText (CurrentTheme().accent_text)
#define kAccentAlt (CurrentTheme().accent_alt)
#define kButton (CurrentTheme().button)
#define kDanger (CurrentTheme().danger)
#define kDangerBg (CurrentTheme().danger_bg)
#define kSuccess (CurrentTheme().success)
#define kSuccessBg (CurrentTheme().success_bg)
#define kWarning (CurrentTheme().warning)
#define kInfo (CurrentTheme().info)
#define kViolet (CurrentTheme().violet)
#define kStale (CurrentTheme().stale)
constexpr char kTag[] = "pixels_ui";
constexpr int kReferencePortraitWidth = 172;
constexpr uint32_t kPowerOffHoldMs = 2000;
constexpr int kReferencePortraitHeight = 320;

struct UiMetrics {
  int width;
  int height;
  int scale_percent;
  int edge;
  int header_height;
  int aggregate_portrait;
  int aggregate_landscape;
  int grid_gap;
};

board::Hardware *hardware;
DiceModel *model;
UiMetrics metrics{};
lv_obj_t *root;
lv_obj_t *content;
lv_obj_t *aggregate;
lv_obj_t *aggregate_mode;
lv_obj_t *aggregate_value;
lv_obj_t *aggregate_clear;
lv_obj_t *count_label;
lv_obj_t *network_status_label;
lv_obj_t *header_title;
lv_obj_t *header_right;
lv_obj_t *battery_body;
lv_obj_t *battery_fill;
lv_obj_t *battery_terminal;
lv_obj_t *battery_bolt;
int rendered_battery_percent = -1;
bool rendered_battery_usb;
bool rendered_battery_valid;
lv_obj_t *settings_page;
lv_obj_t *dice_page;
lv_obj_t *history_page;
lv_obj_t *stats_page;
lv_obj_t *calculator_page;
lv_obj_t *mode_page;
lv_obj_t *power_overlay;
lv_obj_t *reset_dialog;
uint32_t aggregate_press_started_ms;
bool aggregate_press_active;
uint64_t last_activity_ms;
lv_obj_t *stats_status_label;
uint32_t history_pixel_id;
std::size_t rendered_history_count;
uint64_t rendered_history_timestamp;
uint32_t rendered_revision;
uint64_t settings_opened_ms;
uint64_t rendered_pairing_signature;
uint16_t rendered_dashboard_time_signature;
uint32_t rendered_calculator_revision;
bool calculator_defaults_initialized;
NetworkStatus rendered_settings_network_status = NetworkStatus::kOff;
int rendered_settings_battery_percent = -1;
uint8_t rendered_settings_sleep_minutes = 0;
uint32_t rendered_theme_revision = 0;
board::Orientation orientation = board::Orientation::kPortrait;
#ifdef PIXELS_DEV_TOOLS
bool orientation_locked;
#endif

int Scale(int value) {
  return std::max(1, (value * metrics.scale_percent + 50) / 100);
}

void UpdateMetrics() {
  metrics.width = board::DisplayWidth(orientation);
  metrics.height = board::DisplayHeight(orientation);
  const bool landscape = board::IsLandscape(orientation);
  const int width_base =
      landscape ? kReferencePortraitHeight : kReferencePortraitWidth;
  const int height_base =
      landscape ? kReferencePortraitWidth : kReferencePortraitHeight;
  int scale_percent =
      std::min(metrics.width * 100 / width_base,
               metrics.height * 100 / height_base);
  if (board::GetCapabilities().is_amoled) {
    scale_percent += 8;
  }
  metrics.scale_percent = std::clamp(scale_percent, 100, 160);
  metrics.edge = Scale(8);
  metrics.header_height = Scale(26);
  metrics.aggregate_portrait = Scale(66);
  metrics.aggregate_landscape = Scale(78);
  metrics.grid_gap = Scale(4);
}

void OpenStats(lv_event_t *event);
void BuildSettings();
void BuildCalculator();
void OpenCalculator(lv_event_t *event);

lv_color_t Color(uint32_t value) { return lv_color_hex(value); }

const lv_font_t *ResponsiveFont(const lv_font_t *font) {
  if (metrics.scale_percent < 120) {
    return font;
  }
  if (font == &lv_font_montserrat_12) {
    return &lv_font_montserrat_14;
  }
  if (font == &lv_font_montserrat_14) {
    return &lv_font_montserrat_18;
  }
  if (font == &lv_font_montserrat_18) {
    return &lv_font_montserrat_24;
  }
  if (font == &lv_font_montserrat_24) {
    return &lv_font_montserrat_32;
  }
  if (font == &lv_font_montserrat_32) {
    return &lv_font_montserrat_48;
  }
  return font;
}

const lv_font_t *LargerFont(const lv_font_t *font) {
  if (font == &lv_font_montserrat_12) {
    return &lv_font_montserrat_14;
  }
  if (font == &lv_font_montserrat_14) {
    return &lv_font_montserrat_18;
  }
  if (font == &lv_font_montserrat_18) {
    return &lv_font_montserrat_24;
  }
  if (font == &lv_font_montserrat_24) {
    return &lv_font_montserrat_32;
  }
  return font;
}

void AggregateCleared(lv_event_t *) {
  model->ClearAggregate();
}

void BlinkDie(uint32_t pixel_id) {
  const esp_err_t result = RequestPixelsBlink(pixel_id);
  if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) {
    ESP_LOGW(kTag, "Unable to blink Pixel %08lx: %s",
             static_cast<unsigned long>(pixel_id), esp_err_to_name(result));
  }
}

void RefreshDieInfo(uint32_t pixel_id) {
  const esp_err_t result = RequestPixelsInfo(pixel_id);
  if (result != ESP_OK) {
    ESP_LOGW(kTag, "Unable to refresh Pixel %08lx info: %s",
             static_cast<unsigned long>(pixel_id), esp_err_to_name(result));
  }
}

// Steps OFF -> AP -> NET (when a home network is saved) -> OFF.
void WifiToggle(lv_event_t *) {
  const esp_err_t result = CycleWebNetworkMode(model, true);
  SetPixelsScannerWifiActive(IsWebNetworkEnabled());
  if (result != ESP_OK) {
    ESP_LOGE(kTag, "Unable to change Wi-Fi mode: %s", esp_err_to_name(result));
    return;
  }
  rendered_revision = 0;
}

void IdleSleepToggle(lv_event_t *) {
  CycleIdleSleep();
  BuildSettings();
}

void BuildScreen();
void RebuildScreen();

void ThemeToggle(lv_event_t *) {
  CycleTheme();
  // Deferred: the pressed button is destroyed by the rebuild and must not be
  // deleted while its own event is still being dispatched.
  lv_async_call([](void *) { RebuildScreen(); }, nullptr);
}

void StatusLedToggle(lv_event_t *) {
  if (!CycleStatusLedMode()) {
    return;
  }
  BuildSettings();
}

void CloseCalculator(lv_event_t *) {
  model->CancelCalculator();
  lv_obj_add_flag(calculator_page, LV_OBJ_FLAG_HIDDEN);
}

void CalculatorStart(lv_event_t *) {
  model->StartCalculator();
  BuildCalculator();
}

void CalculatorAdjust(lv_event_t *event) {
  const uintptr_t encoded =
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event));
  const auto setting =
      static_cast<CalculatorSetting>((encoded >> 8U) & 0xffU);
  const int8_t delta = static_cast<int8_t>(encoded & 0xffU);
  model->AdjustCalculator(setting, delta);
  BuildCalculator();
}

uint32_t StateColor(pixels::RollState state) {
  switch (state) {
  case pixels::RollState::kRolling:
    return kInfo;
  case pixels::RollState::kHandling:
    return kWarning;
  case pixels::RollState::kCrooked:
    return kDanger;
  case pixels::RollState::kRolled:
    return kSuccess;
  case pixels::RollState::kOnFace:
    return kViolet;
  case pixels::RollState::kUnknown:
  default:
    return kMuted;
  }
}

uint32_t StateBackground(pixels::RollState state) {
  switch (state) {
  case pixels::RollState::kRolling:
  case pixels::RollState::kHandling:
  case pixels::RollState::kCrooked:
  case pixels::RollState::kRolled:
    return ThemeTint(StateColor(state));
  default:
    return kPanel;
  }
}

void OpenDicePage(lv_event_t *);
void OpenModePageFromSettings(lv_event_t *);

void CloseDicePage(lv_event_t *) {
  lv_obj_add_flag(dice_page, LV_OBJ_FLAG_HIDDEN);
}

void CloseSettings(lv_event_t *) {
  const uint64_t now_ms =
      static_cast<uint64_t>(esp_timer_get_time() / 1000);
  if (now_ms - settings_opened_ms < 300) {
    return;
  }
  lv_obj_add_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
}

void PairAction(lv_event_t *event) {
  const uint32_t pixel_id = static_cast<uint32_t>(
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  const Snapshot snapshot =
      model->GetSnapshot(static_cast<uint64_t>(esp_timer_get_time() / 1000));
  bool paired = false;
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    if (snapshot.dice[i].pixel_id == pixel_id) {
      paired = true;
      break;
    }
  }
  const bool changed =
      paired ? model->Unpair(pixel_id) : model->Pair(pixel_id);
  if (changed && !paired) {
    BlinkDie(pixel_id);
    RefreshDieInfo(pixel_id);
  }
  SavePreferences(*model);
  rendered_revision = 0;
}

lv_obj_t *MakeLabel(lv_obj_t *parent, const char *text, const lv_font_t *font,
                    uint32_t color) {
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, ResponsiveFont(font), 0);
  lv_obj_set_style_text_color(label, Color(color), 0);
  return label;
}

// Every tappable button gets a generous invisible hit margin. Fingers pressed
// against the bezel land a few pixels outside the drawn edge/bottom buttons,
// and LVGL only fires CLICKED if press and release both hit the object.
lv_obj_t *MakeButton(lv_obj_t *parent) {
  lv_obj_t *button = lv_button_create(parent);
  lv_obj_set_ext_click_area(button, Scale(12));
  return button;
}

lv_obj_t *MakeMenuLabel(lv_obj_t *parent, const char *text,
                        const lv_font_t *font, uint32_t color) {
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, LargerFont(ResponsiveFont(font)), 0);
  lv_obj_set_style_text_color(label, Color(color), 0);
  return label;
}

void StyleCard(lv_obj_t *object, uint32_t border) {
  lv_obj_set_style_bg_color(object, Color(kPanel), 0);
  lv_obj_set_style_border_color(object, Color(border), 0);
  lv_obj_set_style_border_width(object, 1, 0);
  lv_obj_set_style_radius(object, Scale(8), 0);
  lv_obj_set_style_pad_all(object, Scale(6), 0);
}

void StylePage(lv_obj_t *page) {
  lv_obj_set_size(page, lv_pct(100), lv_pct(100));
  lv_obj_set_style_bg_color(page, Color(kBackground), 0);
  lv_obj_set_style_border_width(page, 0, 0);
  lv_obj_set_style_radius(page, 0, 0);
  lv_obj_set_style_pad_all(page, metrics.edge, 0);
  lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
}

void CloseModePage(lv_event_t *) {
  lv_obj_add_flag(mode_page, LV_OBJ_FLAG_HIDDEN);
}

void ModeSelected(lv_event_t *event) {
  const uintptr_t selection =
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event));
  lv_obj_add_flag(mode_page, LV_OBJ_FLAG_HIDDEN);
  if (selection <= static_cast<uintptr_t>(AggregateMode::kLow)) {
    model->RestoreAggregate(static_cast<AggregateMode>(selection));
    SavePreferences(*model);
    return;
  }

  const auto preset =
      static_cast<CalculatorPreset>(selection - 10U);
  const CalculatorSnapshot snapshot = model->GetCalculatorSnapshot();
  model->AdjustCalculator(
      CalculatorSetting::kPreset,
      static_cast<int>(preset) - static_cast<int>(snapshot.config.preset));
  OpenCalculator(nullptr);
}

void AddModeOption(lv_obj_t *page, int y, const char *label,
                   uintptr_t selection, bool selected) {
  lv_obj_t *button = MakeButton(page);
  lv_obj_set_size(button, lv_pct(100), Scale(42));
  lv_obj_set_pos(button, 0, y);
  lv_obj_set_style_bg_color(button, Color(selected ? kAccent : kPanel), 0);
  lv_obj_add_event_cb(button, ModeSelected, LV_EVENT_CLICKED,
                      reinterpret_cast<void *>(selection));
  lv_obj_t *text =
      MakeMenuLabel(button, label, &lv_font_montserrat_12,
                    selected ? kOnAccent : kText);
  lv_obj_align(text, LV_ALIGN_LEFT_MID, Scale(4), 0);
}

void BuildModePage() {
  const Snapshot dashboard = model->GetSnapshot(
      static_cast<uint64_t>(esp_timer_get_time() / 1000));
  const CalculatorSnapshot calculator = model->GetCalculatorSnapshot();
  lv_obj_clean(mode_page);
  StylePage(mode_page);
  lv_obj_add_flag(mode_page, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(mode_page, LV_DIR_VER);

  lv_obj_t *title =
      MakeMenuLabel(mode_page, "ROLL MODE", &lv_font_montserrat_14, kText);
  lv_obj_set_pos(title, Scale(2), Scale(6));
  lv_obj_t *back = MakeButton(mode_page);
  lv_obj_set_size(back, Scale(64), Scale(34));
  lv_obj_align(back, LV_ALIGN_TOP_RIGHT, 0, 0);
  lv_obj_set_style_bg_color(back, Color(kButton), 0);
  lv_obj_add_event_cb(back, CloseModePage, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *back_label =
      MakeMenuLabel(back, "BACK", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(back_label);

  int y = Scale(44);
  lv_obj_t *results =
      MakeMenuLabel(mode_page, "ROLL RESULTS", &lv_font_montserrat_12, kMuted);
  lv_obj_set_pos(results, Scale(2), y);
  y += Scale(22);
  AddModeOption(mode_page, y, "SUM", 0,
                dashboard.aggregate_mode == AggregateMode::kSum);
  y += Scale(46);
  AddModeOption(mode_page, y, "HIGHEST", 1,
                dashboard.aggregate_mode == AggregateMode::kHigh);
  y += Scale(46);
  AddModeOption(mode_page, y, "LOWEST", 2,
                dashboard.aggregate_mode == AggregateMode::kLow);
  y += Scale(54);

  lv_obj_t *guided =
      MakeMenuLabel(mode_page, "GUIDED ROLLS", &lv_font_montserrat_12, kMuted);
  lv_obj_set_pos(guided, Scale(2), y);
  y += Scale(22);
  for (int preset = static_cast<int>(CalculatorPreset::kD20Check);
       preset <= static_cast<int>(CalculatorPreset::kDamagePool); ++preset) {
    const auto value = static_cast<CalculatorPreset>(preset);
    AddModeOption(mode_page, y, CalculatorPresetName(value),
                  static_cast<uintptr_t>(preset) + 10U,
                  calculator.config.preset == value);
    y += Scale(46);
  }
}

void AggregateClicked(lv_event_t *) {
  if (IsPowerOffPending()) {
    return;
  }
  BuildModePage();
  lv_obj_remove_flag(mode_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(mode_page);
}

void ShowPowerOffOverlay(const char *message) {
  if (power_overlay == nullptr) {
    power_overlay = lv_obj_create(root);
    lv_obj_set_size(power_overlay, lv_pct(100), lv_pct(100));
    lv_obj_set_pos(power_overlay, 0, 0);
    lv_obj_set_style_bg_color(power_overlay, Color(kBackground), 0);
    lv_obj_set_style_border_width(power_overlay, 0, 0);
    lv_obj_set_style_radius(power_overlay, 0, 0);
    lv_obj_t *label =
        MakeLabel(power_overlay, message, &lv_font_montserrat_18, kMuted);
    lv_obj_center(label);
  }
  lv_obj_move_foreground(power_overlay);
  lv_refr_now(nullptr);
}

void BeginPowerOff(const char *message) {
  if (!IsPowerOffSupported() || IsPowerOffPending()) {
    return;
  }
  ShowPowerOffOverlay(message);
  RequestPowerOff(message);
}

void CloseResetDialog(lv_event_t *) {
  if (reset_dialog != nullptr) {
    lv_obj_delete(reset_dialog);
    reset_dialog = nullptr;
  }
}

void ConfirmFactoryReset(lv_event_t *) {
  ESP_LOGW(kTag, "Factory reset confirmed from settings");
  ShowPowerOffOverlay("Resetting...");
  vTaskDelay(pdMS_TO_TICKS(300));
  FactoryReset();
}

void OpenResetDialog(lv_event_t *) {
  if (reset_dialog != nullptr) {
    return;
  }
  reset_dialog = lv_obj_create(root);
  lv_obj_set_size(reset_dialog, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(reset_dialog, 0, 0);
  lv_obj_set_style_bg_color(reset_dialog, Color(kBackground), 0);
  lv_obj_set_style_bg_opa(reset_dialog, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(reset_dialog, 0, 0);
  lv_obj_set_style_radius(reset_dialog, 0, 0);
  lv_obj_set_style_pad_all(reset_dialog, Scale(12), 0);
  lv_obj_remove_flag(reset_dialog, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *title =
      MakeLabel(reset_dialog, "FACTORY RESET?", &lv_font_montserrat_18, kText);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, Scale(30));

  lv_obj_t *body = MakeLabel(reset_dialog,
                             "Removes all paired dice,\nWi-Fi and settings,\n"
                             "then restarts the hub.",
                             &lv_font_montserrat_12, kMuted);
  lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_align(body, LV_ALIGN_CENTER, 0, -Scale(10));

  lv_obj_update_layout(reset_dialog);
  const int button_width =
      std::max(static_cast<int>(lv_obj_get_content_width(reset_dialog) - Scale(10)) / 2,
               Scale(60));
  lv_obj_t *cancel = MakeButton(reset_dialog);
  lv_obj_set_size(cancel, button_width, Scale(40));
  lv_obj_align(cancel, LV_ALIGN_BOTTOM_LEFT, 0, -Scale(20));
  lv_obj_set_style_bg_color(cancel, Color(kButton), 0);
  lv_obj_add_event_cb(cancel, CloseResetDialog, LV_EVENT_CLICKED, nullptr);
  lv_obj_center(MakeMenuLabel(cancel, "CANCEL", &lv_font_montserrat_12, kOnAccent));

  lv_obj_t *confirm = MakeButton(reset_dialog);
  lv_obj_set_size(confirm, button_width, Scale(40));
  lv_obj_align(confirm, LV_ALIGN_BOTTOM_RIGHT, 0, -Scale(20));
  lv_obj_set_style_bg_color(confirm, Color(kDangerBg), 0);
  lv_obj_add_event_cb(confirm, ConfirmFactoryReset, LV_EVENT_CLICKED, nullptr);
  lv_obj_center(MakeMenuLabel(confirm, "RESET", &lv_font_montserrat_12, kOnAccent));

  lv_obj_move_foreground(reset_dialog);
}

void ManualPowerOff(lv_event_t *) {
  ESP_LOGI(kTag, "Power off selected from settings");
  BeginPowerOff("Powering off");
}

void AggregatePressTracker(lv_event_t *event) {
  if (!IsPowerOffSupported()) {
    return;
  }
  switch (lv_event_get_code(event)) {
  case LV_EVENT_PRESSED:
    aggregate_press_started_ms = lv_tick_get();
    aggregate_press_active = true;
    break;
  case LV_EVENT_PRESSING:
    if (aggregate_press_active &&
        lv_tick_elaps(aggregate_press_started_ms) >= kPowerOffHoldMs) {
      aggregate_press_active = false;
      ESP_LOGI(kTag, "Aggregate held; powering off");
      BeginPowerOff("Powering off");
    }
    break;
  case LV_EVENT_RELEASED:
  case LV_EVENT_PRESS_LOST:
    aggregate_press_active = false;
    break;
  default:
    break;
  }
}

// Keeps a page title clear of the button(s) on the right by capping its width
// and eliding with dots; `reserved` is the width taken by those buttons.
void FitPageTitle(lv_obj_t *title, lv_obj_t *page, int reserved) {
  lv_obj_update_layout(page);
  lv_obj_set_width(title,
                   std::max<lv_coord_t>(lv_obj_get_content_width(page) -
                                            reserved - Scale(10),
                                        Scale(48)));
  lv_obj_set_height(title, lv_font_get_line_height(lv_obj_get_style_text_font(
                               title, LV_PART_MAIN)));
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
}

// `bottom` tucks the gauge into the bottom-right corner (next to the state
// ring) for tiles too narrow to share the top row with the type label.
void MakeBatteryIndicator(lv_obj_t *parent, const Die &die, bool stale,
                          bool bottom = false) {
  // Same tiers as the hub gauge; battery_state 1 is the die's own "low" flag.
  const bool die_low = die.battery_state == 1 || die.battery < 15;
  const uint32_t color = stale          ? kStale
                         : die.charging ? kSuccess
                         : die_low      ? kDanger
                         : die.battery <= 25 ? kWarning
                                             : kMuted;
  const lv_align_t corner = bottom ? LV_ALIGN_BOTTOM_RIGHT : LV_ALIGN_TOP_RIGHT;
  lv_obj_t *body = lv_obj_create(parent);
  lv_obj_set_size(body, Scale(18), Scale(10));
  lv_obj_align(body, corner, -Scale(4), bottom ? -Scale(1) : 0);
  lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(body, Scale(1), 0);
  lv_obj_set_style_border_color(body, Color(color), 0);
  lv_obj_set_style_radius(body, Scale(2), 0);
  lv_obj_set_style_pad_all(body, 0, 0);
  lv_obj_remove_flag(body, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(body, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t *fill = lv_obj_create(body);
  const int fill_width = (Scale(14) * die.battery + 99) / 100;
  lv_obj_set_size(fill, std::max(fill_width, Scale(1)), Scale(6));
  lv_obj_align(fill, LV_ALIGN_LEFT_MID, Scale(1), 0);
  lv_obj_set_style_bg_color(fill, Color(color), 0);
  lv_obj_set_style_bg_opa(fill, die.battery == 0 ? LV_OPA_TRANSP : LV_OPA_COVER,
                         0);
  lv_obj_set_style_border_width(fill, 0, 0);
  lv_obj_set_style_radius(fill, Scale(1), 0);
  lv_obj_set_style_pad_all(fill, 0, 0);
  lv_obj_remove_flag(fill, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(fill, LV_OBJ_FLAG_CLICKABLE);

  lv_obj_t *terminal = lv_obj_create(parent);
  lv_obj_set_size(terminal, Scale(3), Scale(6));
  lv_obj_align(terminal, corner, 0, bottom ? -Scale(3) : Scale(2));
  lv_obj_set_style_bg_color(terminal, Color(color), 0);
  lv_obj_set_style_border_width(terminal, 0, 0);
  lv_obj_set_style_radius(terminal, Scale(1), 0);
  lv_obj_set_style_pad_all(terminal, 0, 0);
  lv_obj_remove_flag(terminal, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(terminal, LV_OBJ_FLAG_CLICKABLE);
}

void CloseHistory(lv_event_t *) {
  BlinkDie(history_pixel_id);
  lv_obj_add_flag(stats_page, LV_OBJ_FLAG_HIDDEN);
  history_pixel_id = 0;
  rendered_history_count = 0;
  rendered_history_timestamp = 0;
  lv_obj_add_flag(history_page, LV_OBJ_FLAG_HIDDEN);
}

void CloseStats(lv_event_t *) {
  lv_obj_add_flag(stats_page, LV_OBJ_FLAG_HIDDEN);
}

void UnpairFromStats(lv_event_t *) {
  if (history_pixel_id != 0 && model->Unpair(history_pixel_id)) {
    SavePreferences(*model);
  }
  history_pixel_id = 0;
  rendered_history_count = 0;
  rendered_history_timestamp = 0;
  rendered_revision = 0;
  lv_obj_add_flag(stats_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(history_page, LV_OBJ_FLAG_HIDDEN);
}

void UpdateStatsStatus(const Die *die) {
  if (stats_status_label == nullptr) {
    return;
  }
  if (die == nullptr) {
    lv_label_set_text(stats_status_label, "DIE NOT AVAILABLE");
    return;
  }
  char status[224];
  if (die->has_connected_info && die->has_temperature) {
    std::snprintf(
        status, sizeof(status),
        "ID %08lx\nBATTERY %u%%  %s\nSTATE %s\nSIGNAL %ddBm\n"
        "FIRMWARE %u\nPROFILE %08lx\nFLASH %lu bytes\n"
        "MCU %.1fC  BAT %.1fC",
        static_cast<unsigned long>(die->pixel_id),
        die->battery, die->charging ? "YES" : "NO",
        pixels::RollStateName(die->roll_state), die->rssi,
        die->firmware_version,
        static_cast<unsigned long>(die->profile_hash),
        static_cast<unsigned long>(die->available_flash),
        die->mcu_temperature_centi_c / 100.0,
        die->battery_temperature_centi_c / 100.0);
  } else if (die->has_connected_info) {
    std::snprintf(
        status, sizeof(status),
        "ID %08lx\nBATTERY %u%%  %s\nSTATE %s\nSIGNAL %ddBm\n"
        "FIRMWARE %u\nPROFILE %08lx\nFLASH %lu bytes",
                  static_cast<unsigned long>(die->pixel_id),
                  die->battery, die->charging ? "YES" : "NO",
                  pixels::RollStateName(die->roll_state), die->rssi,
                  die->firmware_version,
                  static_cast<unsigned long>(die->profile_hash),
                  static_cast<unsigned long>(die->available_flash));
  } else {
    std::snprintf(
        status, sizeof(status),
        "ID %08lx\nBATTERY %u%%  %s\nSTATE %s\nSIGNAL %ddBm\n"
        "REFRESHING DETAILS",
                  static_cast<unsigned long>(die->pixel_id),
                  die->battery, die->charging ? "YES" : "NO",
                  pixels::RollStateName(die->roll_state), die->rssi);
  }
  lv_label_set_text(stats_status_label, status);
}

const Die *FindSnapshotDie(const Snapshot &snapshot, uint32_t pixel_id) {
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    if (snapshot.dice[i].pixel_id == pixel_id) {
      return &snapshot.dice[i];
    }
  }
  return nullptr;
}

// Snapshot and RollHistory are several KB each; callers pass the copies they
// already hold so this never stacks a second set inside the LVGL task.
void BuildHistory(uint32_t pixel_id, const Snapshot &snapshot,
                  const RollHistory &history, uint64_t now_ms) {
  const Die *selected = FindSnapshotDie(snapshot, pixel_id);
  rendered_history_count = history.count;
  rendered_history_timestamp =
      history.count == 0 ? 0 : history.events[0].timestamp_ms;

  lv_obj_clean(history_page);
  StylePage(history_page);

  char heading[32] = "ROLLS";
  if (selected != nullptr) {
    std::snprintf(heading, sizeof(heading), "%s ROLLS",
                  pixels::DieTypeName(selected->type));
  }
  lv_obj_t *title =
      MakeMenuLabel(history_page, heading, &lv_font_montserrat_12, kText);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, Scale(2), Scale(2));
  lv_obj_set_width(
      title,
      std::max<lv_coord_t>(lv_obj_get_width(history_page) - Scale(134),
                           Scale(48)));
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);

  lv_obj_t *done = MakeButton(history_page);
  lv_obj_set_size(done, Scale(60), Scale(34));
  lv_obj_align(done, LV_ALIGN_TOP_RIGHT, 0, -Scale(2));
  lv_obj_set_style_bg_color(done, Color(kAccent), 0);
  lv_obj_add_event_cb(done, CloseHistory, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *done_label =
      MakeMenuLabel(done, "BACK", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(done_label);

  lv_obj_t *info = MakeButton(history_page);
  lv_obj_set_size(info, Scale(60), Scale(34));
  lv_obj_align(info, LV_ALIGN_TOP_RIGHT, -Scale(64), -Scale(2));
  lv_obj_set_style_bg_color(info, Color(kButton), 0);
  lv_obj_add_event_cb(info, OpenStats, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *info_label =
      MakeMenuLabel(info, "INFO", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(info_label);

  lv_obj_t *list = lv_obj_create(history_page);
  lv_obj_set_size(list, lv_pct(100),
                  std::max<lv_coord_t>(
                      lv_obj_get_height(history_page) - Scale(44), Scale(60)));
  lv_obj_set_pos(list, 0, Scale(38));
  lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);

  if (history.count == 0) {
    lv_obj_t *empty =
        MakeLabel(list, "NO COMPLETED ROLLS", &lv_font_montserrat_14, kMuted);
    lv_obj_set_width(empty, lv_pct(100));
    lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, 0);
    return;
  }

  for (std::size_t i = 0; i < history.count; ++i) {
    const RollEvent &event = history.events[i];
    lv_obj_t *row = lv_obj_create(list);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, Scale(36));
    StyleCard(row, kButton);

    char number[16];
    std::snprintf(number, sizeof(number), "#%u",
                  static_cast<unsigned>(i + 1));
    lv_obj_t *index =
        MakeLabel(row, number, &lv_font_montserrat_12, kMuted);
    lv_obj_align(index, LV_ALIGN_LEFT_MID, 0, 0);

    char age[32];
    std::snprintf(age, sizeof(age), "%llus ago",
                  static_cast<unsigned long long>(
                      (now_ms - event.timestamp_ms) / 1000));
    lv_obj_t *time = MakeLabel(row, age, &lv_font_montserrat_12, kMuted);
    lv_obj_align(time, LV_ALIGN_CENTER, 0, 0);

    char value[8];
    std::snprintf(value, sizeof(value), "%d", event.value);
    lv_obj_t *roll =
        MakeLabel(row, value, &lv_font_montserrat_18, kText);
    lv_obj_align(roll, LV_ALIGN_RIGHT_MID, 0, 0);
  }
}

void BuildStats(uint32_t pixel_id, const Snapshot &snapshot) {
  const Die *selected = FindSnapshotDie(snapshot, pixel_id);

  stats_status_label = nullptr;
  lv_obj_clean(stats_page);
  StylePage(stats_page);

  lv_obj_t *title =
      MakeMenuLabel(stats_page, "DIE INFO", &lv_font_montserrat_14, kText);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, Scale(2), Scale(2));

  lv_obj_t *back = MakeButton(stats_page);
  lv_obj_set_size(back, Scale(64), Scale(34));
  lv_obj_align(back, LV_ALIGN_TOP_RIGHT, 0, -Scale(2));
  lv_obj_set_style_bg_color(back, Color(kAccent), 0);
  lv_obj_add_event_cb(back, CloseStats, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *back_label =
      MakeMenuLabel(back, "BACK", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(back_label);

  lv_obj_t *details = lv_obj_create(stats_page);
  lv_obj_set_size(details, lv_pct(100),
                  std::max<lv_coord_t>(
                      lv_obj_get_height(stats_page) - Scale(86), Scale(50)));
  lv_obj_set_pos(details, 0, Scale(38));
  lv_obj_set_style_bg_opa(details, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(details, 0, 0);
  lv_obj_set_style_pad_all(details, Scale(2), 0);

  stats_status_label =
      MakeMenuLabel(details, "", &lv_font_montserrat_12, kMuted);
  lv_obj_set_width(stats_status_label, lv_pct(100));
  lv_label_set_long_mode(stats_status_label, LV_LABEL_LONG_WRAP);
  UpdateStatsStatus(selected);

  lv_obj_t *unpair = MakeButton(stats_page);
  lv_obj_set_size(unpair, lv_pct(100), Scale(42));
  lv_obj_align(unpair, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_color(unpair, Color(kDangerBg), 0);
  lv_obj_add_event_cb(unpair, UnpairFromStats, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *unpair_label =
      MakeMenuLabel(unpair, "UNPAIR DIE", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(unpair_label);
}

void OpenStats(lv_event_t *) {
  if (history_pixel_id == 0) {
    return;
  }
  RefreshDieInfo(history_pixel_id);
  {
    const Snapshot snapshot = model->GetSnapshot(
        static_cast<uint64_t>(esp_timer_get_time() / 1000));
    BuildStats(history_pixel_id, snapshot);
  }
  lv_obj_remove_flag(stats_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(stats_page);
}

void OpenHistory(lv_event_t *event) {
  history_pixel_id = static_cast<uint32_t>(
      reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  BlinkDie(history_pixel_id);
  {
    const uint64_t now_ms =
        static_cast<uint64_t>(esp_timer_get_time() / 1000);
    const Snapshot snapshot = model->GetSnapshot(now_ms);
    const RollHistory history = model->GetRollHistory(history_pixel_id);
    BuildHistory(history_pixel_id, snapshot, history, now_ms);
  }
  lv_obj_remove_flag(history_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(history_page);
}

uint64_t PairingSignature(const Snapshot &snapshot) {
  uint64_t signature = 1469598103934665603ULL;
  auto mix = [&signature](uint32_t value) {
    signature ^= value;
    signature *= 1099511628211ULL;
  };
  mix(static_cast<uint32_t>(snapshot.dice_count));
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    mix(snapshot.dice[i].pixel_id);
  }
  mix(0xffffffffU);
  mix(static_cast<uint32_t>(snapshot.candidate_count));
  for (std::size_t i = 0; i < snapshot.candidate_count; ++i) {
    mix(snapshot.candidates[i].pixel_id);
  }
  mix(static_cast<uint32_t>(GetStatusLedMode()));
  return signature;
}

uint16_t DashboardTimeSignature(const Snapshot &snapshot, uint64_t now_ms) {
  uint16_t signature = 0;
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    const Die &die = snapshot.dice[i];
    if (die.last_activity_ms != 0 &&
        now_ms - die.last_activity_ms <= kDieActiveMs) {
      signature |= static_cast<uint16_t>(1U << i);
    }
    if (die.last_seen_ms == 0 || now_ms - die.last_seen_ms > kDieOfflineMs) {
      signature |= static_cast<uint16_t>(1U << (i + kMaxDice));
    }
  }
  return signature;
}

void BuildSettings() {
  rendered_settings_network_status = GetWebNetworkStatus();
  lv_obj_clean(settings_page);
  StylePage(settings_page);
  lv_obj_add_flag(settings_page, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(settings_page, LV_DIR_VER);

  const BatteryStatus battery = GetBatteryStatus();
  rendered_settings_battery_percent = battery.valid ? battery.percent : -1;
  rendered_settings_sleep_minutes = IdleSleepMinutes();
  lv_obj_t *title =
      MakeMenuLabel(settings_page, "SETTINGS", &lv_font_montserrat_14, kText);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, Scale(2), Scale(2));
  FitPageTitle(title, settings_page, Scale(64));
  lv_obj_t *done = MakeButton(settings_page);
  lv_obj_set_size(done, Scale(64), Scale(34));
  lv_obj_align(done, LV_ALIGN_TOP_RIGHT, 0, -Scale(2));
  lv_obj_set_style_bg_color(done, Color(kAccent), 0);
  lv_obj_add_event_cb(done, CloseSettings, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *done_label =
      MakeMenuLabel(done, "DONE", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(done_label);

  const NetworkStatus network_status = rendered_settings_network_status;
  const bool network_enabled = network_status != NetworkStatus::kOff;
  // Settings rows share the DONE button's proportions: 34 px tall with a
  // 6 px gap so they read as buttons rather than list entries.
  constexpr int kRowHeight = 34;
  constexpr int kRowStep = 40;
  int list_top = Scale(38);
  auto add_setting = [&](uint32_t background, lv_event_cb_t handler,
                     const char *text) {
    lv_obj_t *row = MakeButton(settings_page);
    lv_obj_set_size(row, lv_pct(100), Scale(kRowHeight));
    lv_obj_set_pos(row, 0, list_top);
    lv_obj_set_style_bg_color(row, Color(background), 0);
    lv_obj_set_style_radius(row, Scale(8), 0);
    lv_obj_add_event_cb(row, handler, LV_EVENT_CLICKED, nullptr);
    lv_obj_center(MakeMenuLabel(row, text, &lv_font_montserrat_12, kOnAccent));
    list_top += Scale(kRowStep);
    return row;
  };

  add_setting(kAccent, OpenDicePage, LV_SYMBOL_BLUETOOTH " PAIR DICE");
  add_setting(kButton, OpenModePageFromSettings, "ROLL MODE");

  char wifi_text[32];
  std::snprintf(wifi_text, sizeof(wifi_text), "WIFI %s",
                NetworkStatusName(network_status));
  add_setting(network_enabled ? kSuccessBg : kButton, WifiToggle, wifi_text);
  if (network_enabled) {
    char address[16];
    char address_text[40];
    std::snprintf(address_text, sizeof(address_text), "http://%s",
                  GetWebAddress(address, sizeof(address)));
    lv_obj_t *address_label = MakeMenuLabel(
        settings_page, address_text, &lv_font_montserrat_12, kMuted);
    lv_obj_set_pos(address_label, 0, list_top - Scale(kRowStep - kRowHeight));
    lv_obj_set_width(address_label, lv_pct(100));
    lv_obj_set_style_text_align(address_label, LV_TEXT_ALIGN_CENTER, 0);
    list_top += Scale(18);
  }

  if (StatusLedSupported()) {
    char status_led_text[32];
    std::snprintf(status_led_text, sizeof(status_led_text), "STATUS LIGHT %s",
                  StatusLedModeName(GetStatusLedMode()));
    add_setting(GetStatusLedMode() == StatusLedMode::kOff ? kButton : kAccentAlt,
            StatusLedToggle, status_led_text);
  }

  char theme_text[40];
  std::snprintf(theme_text, sizeof(theme_text), "THEME %s",
                CurrentTheme().name);
  add_setting(kAccentAlt, ThemeToggle, theme_text);

  if (IsPowerOffSupported()) {
    char sleep_text[32];
    std::snprintf(sleep_text, sizeof(sleep_text), "AUTO SLEEP %s",
                  IdleSleepName());
    add_setting(IdleSleepMinutes() == 0 ? kButton : kAccentAlt, IdleSleepToggle,
            sleep_text);

    char power_text[48];
    if (battery.supported && battery.valid) {
      std::snprintf(power_text, sizeof(power_text),
                    LV_SYMBOL_POWER " POWER OFF  -  %d%%", battery.percent);
    } else {
      std::snprintf(power_text, sizeof(power_text), LV_SYMBOL_POWER " POWER OFF");
    }
    add_setting(kDangerBg, ManualPowerOff, power_text);
  }

  lv_obj_t *reset = add_setting(kPanel, OpenResetDialog,
                                LV_SYMBOL_WARNING " FACTORY RESET");
  lv_obj_set_style_border_width(reset, Scale(1), 0);
  lv_obj_set_style_border_color(reset, Color(kDangerBg), 0);
  lv_obj_set_style_text_color(lv_obj_get_child(reset, 0), Color(kDanger), 0);
}

void BuildDicePage(const Snapshot &snapshot) {
  rendered_pairing_signature = PairingSignature(snapshot);
  lv_obj_clean(dice_page);
  StylePage(dice_page);

  lv_obj_t *title =
      MakeMenuLabel(dice_page, "PAIR DICE", &lv_font_montserrat_14, kText);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, Scale(2), Scale(2));
  FitPageTitle(title, dice_page, Scale(64));
  lv_obj_t *back = MakeButton(dice_page);
  lv_obj_set_size(back, Scale(64), Scale(34));
  lv_obj_align(back, LV_ALIGN_TOP_RIGHT, 0, -Scale(2));
  lv_obj_set_style_bg_color(back, Color(kButton), 0);
  lv_obj_add_event_cb(back, CloseDicePage, LV_EVENT_CLICKED, nullptr);
  lv_obj_center(MakeMenuLabel(back, "BACK", &lv_font_montserrat_12, kOnAccent));

  const int list_top = Scale(38);
  lv_obj_t *list = lv_obj_create(dice_page);
  const int page_height = lv_obj_get_height(dice_page);
  lv_obj_set_size(list, lv_pct(100),
                  std::max(page_height - list_top - Scale(6), Scale(60)));
  lv_obj_set_pos(list, 0, list_top);
  lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(list, 0, 0);
  lv_obj_set_style_pad_all(list, 0, 0);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);

  auto add_row = [list](const Die &die, bool paired) {
    lv_obj_t *row = lv_obj_create(list);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, Scale(56));
    StyleCard(row, paired ? kSuccess : kInfo);

    char heading[32];
    std::snprintf(heading, sizeof(heading), "%s  %s",
                  pixels::DieTypeName(die.type),
                  die.name[0] == '\0' ? "Pixel" : die.name);
    // Keep the text clear of the action button; long names are elided.
    lv_obj_update_layout(row);
    const int text_width =
        std::max(static_cast<int>(lv_obj_get_content_width(row)) -
                     Scale(64) - Scale(6),
                 Scale(40));
    lv_obj_t *name =
        MakeMenuLabel(row, heading, &lv_font_montserrat_12, kText);
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
    lv_obj_set_size(
        name, text_width,
        lv_font_get_line_height(lv_obj_get_style_text_font(name, LV_PART_MAIN)));
    lv_obj_align(name, LV_ALIGN_TOP_LEFT, 0, 0);

    char detail[24];
    std::snprintf(detail, sizeof(detail), "SIGNAL %ddBm", die.rssi);
    lv_obj_t *info = MakeLabel(row, detail, &lv_font_montserrat_12, kMuted);
    lv_label_set_long_mode(info, LV_LABEL_LONG_DOT);
    lv_obj_set_size(
        info, text_width,
        lv_font_get_line_height(lv_obj_get_style_text_font(info, LV_PART_MAIN)));
    lv_obj_align(info, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    lv_obj_t *button = MakeButton(row);
    lv_obj_set_size(button, Scale(64), Scale(34));
    lv_obj_align(button, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(button, Color(paired ? kButton : kAccent), 0);
    lv_obj_add_event_cb(
        button, PairAction, LV_EVENT_CLICKED,
        reinterpret_cast<void *>(static_cast<uintptr_t>(die.pixel_id)));
    lv_obj_t *button_label =
        MakeMenuLabel(button, paired ? "REMOVE" : "ADD",
                      &lv_font_montserrat_12, kOnAccent);
    lv_obj_center(button_label);
  };

  for (std::size_t i = 0; i < snapshot.candidate_count; ++i) {
    add_row(snapshot.candidates[i], false);
  }
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    add_row(snapshot.dice[i], true);
  }
  if (snapshot.candidate_count == 0 && snapshot.dice_count == 0) {
    lv_obj_t *hint = MakeMenuLabel(list, "WAKE A DIE TO FIND IT",
                                   &lv_font_montserrat_12, kMuted);
    lv_obj_set_style_pad_top(hint, Scale(12), 0);
  }
}

void OpenDicePage(lv_event_t *) {
  const uint64_t now_ms =
      static_cast<uint64_t>(esp_timer_get_time() / 1000);
  BuildDicePage(model->GetSnapshot(now_ms));
  lv_obj_remove_flag(dice_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(dice_page);
}

void OpenModePageFromSettings(lv_event_t *) {
  BuildModePage();
  lv_obj_remove_flag(mode_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(mode_page);
}

void OpenSettings(lv_event_t *) {
  BuildSettings();
  settings_opened_ms = static_cast<uint64_t>(esp_timer_get_time() / 1000);
  lv_obj_remove_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(settings_page);
}

void AddCalculatorControl(lv_obj_t *parent, int y, const char *label,
                          const char *value, CalculatorSetting setting,
                          bool toggle = false) {
  const int width = lv_obj_get_content_width(parent);
  lv_obj_t *caption =
      MakeMenuLabel(parent, label, &lv_font_montserrat_12, kMuted);
  lv_obj_set_pos(caption, Scale(2), y + Scale(10));

  if (!toggle) {
    lv_obj_t *minus = MakeButton(parent);
    lv_obj_set_size(minus, Scale(34), Scale(32));
    lv_obj_set_pos(minus, width - Scale(108), y);
    lv_obj_set_style_bg_color(minus, Color(kButton), 0);
    const uintptr_t encoded =
        (static_cast<uintptr_t>(setting) << 8U) | 0xffU;
    lv_obj_add_event_cb(minus, CalculatorAdjust, LV_EVENT_CLICKED,
                        reinterpret_cast<void *>(encoded));
    lv_obj_t *minus_label =
        MakeMenuLabel(minus, "-", &lv_font_montserrat_18, kOnAccent);
    lv_obj_center(minus_label);
  }

  lv_obj_t *value_button = MakeButton(parent);
  lv_obj_set_size(value_button, Scale(toggle ? 72 : 34), Scale(32));
  lv_obj_set_pos(value_button, width - Scale(toggle ? 74 : 70), y);
  lv_obj_set_style_bg_color(value_button, Color(toggle ? kAccent : kPanel),
                            0);
  if (toggle) {
    const uintptr_t encoded =
        (static_cast<uintptr_t>(setting) << 8U) | 1U;
    lv_obj_add_event_cb(value_button, CalculatorAdjust, LV_EVENT_CLICKED,
                        reinterpret_cast<void *>(encoded));
  }
  lv_obj_t *value_label =
      MakeMenuLabel(value_button, value, &lv_font_montserrat_12,
                    toggle ? kOnAccent : kText);
  lv_obj_center(value_label);

  if (!toggle) {
    lv_obj_t *plus = MakeButton(parent);
    lv_obj_set_size(plus, Scale(34), Scale(32));
    lv_obj_set_pos(plus, width - Scale(34), y);
    lv_obj_set_style_bg_color(plus, Color(kButton), 0);
    const uintptr_t encoded =
        (static_cast<uintptr_t>(setting) << 8U) | 1U;
    lv_obj_add_event_cb(plus, CalculatorAdjust, LV_EVENT_CLICKED,
                        reinterpret_cast<void *>(encoded));
    lv_obj_t *plus_label =
        MakeMenuLabel(plus, "+", &lv_font_montserrat_18, kOnAccent);
    lv_obj_center(plus_label);
  }
}

void BuildCalculator() {
  rendered_calculator_revision = model->Revision();
  const CalculatorSnapshot snapshot = model->GetCalculatorSnapshot();
  lv_obj_clean(calculator_page);
  StylePage(calculator_page);
  const bool landscape = board::IsLandscape(orientation);
  if (landscape) {
    lv_obj_add_flag(calculator_page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(calculator_page, LV_DIR_VER);
  }

  lv_obj_t *title =
      MakeMenuLabel(calculator_page, "CALCULATOR", &lv_font_montserrat_12,
                    kText);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, Scale(2), Scale(2));
  FitPageTitle(title, calculator_page, Scale(64));
  lv_obj_t *back = MakeButton(calculator_page);
  lv_obj_set_size(back, Scale(64), Scale(34));
  lv_obj_align(back, LV_ALIGN_TOP_RIGHT, 0, -Scale(2));
  lv_obj_set_style_bg_color(back, Color(kButton), 0);
  lv_obj_add_event_cb(back, CloseCalculator, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *back_label =
      MakeMenuLabel(back, snapshot.status == CalculatorStatus::kRolling
                              ? "CANCEL"
                              : "BACK",
                    &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(back_label);

  if (snapshot.status == CalculatorStatus::kRolling ||
      snapshot.status == CalculatorStatus::kComplete) {
    lv_obj_t *preset =
        MakeLabel(calculator_page, CalculatorPresetName(snapshot.config.preset),
                  &lv_font_montserrat_12, kInfo);
    lv_obj_set_pos(preset, Scale(2), Scale(38));

    lv_obj_t *instruction =
        MakeLabel(calculator_page, snapshot.instruction,
                  &lv_font_montserrat_14, kText);
    lv_obj_set_width(instruction, lv_pct(100));
    lv_obj_set_pos(instruction, Scale(2), Scale(62));
    lv_label_set_long_mode(instruction, LV_LABEL_LONG_WRAP);

    char progress[48];
    std::snprintf(progress, sizeof(progress), "%u of %u rolls complete",
                  snapshot.completed_rolls, snapshot.total_rolls);
    lv_obj_t *progress_label =
        MakeLabel(calculator_page, progress, &lv_font_montserrat_12, kMuted);
    lv_obj_set_pos(progress_label, Scale(2), Scale(116));

    if (snapshot.status == CalculatorStatus::kComplete) {
      // Long verdicts ("17 - SUCCESS DC 10") drop to the medium font so they
      // wrap to two lines instead of spilling over the progress text.
      const bool long_result = std::strlen(snapshot.result_text) > 8;
      lv_obj_t *result =
          MakeLabel(calculator_page, snapshot.result_text,
                    long_result ? &lv_font_montserrat_24
                                : &lv_font_montserrat_32,
                    snapshot.has_check && !snapshot.check_passed
                        ? kDanger
                        : kSuccess);
      lv_obj_set_width(result, lv_pct(100));
      lv_obj_set_style_text_align(result, LV_TEXT_ALIGN_CENTER, 0);
      lv_label_set_long_mode(result, LV_LABEL_LONG_WRAP);
      if (landscape) {
        lv_obj_set_pos(result, 0, Scale(140));
      } else {
        // Centre within the gap below the progress line and above the button.
        lv_obj_update_layout(calculator_page);
        const int top = Scale(140);
        const int bottom =
            lv_obj_get_content_height(calculator_page) - Scale(48);
        lv_obj_align(result, LV_ALIGN_CENTER, 0,
                     (top + bottom) / 2 -
                         lv_obj_get_content_height(calculator_page) / 2);
      }

      lv_obj_t *again = MakeButton(calculator_page);
      lv_obj_set_size(again, lv_pct(100), Scale(40));
      if (landscape) {
        lv_obj_set_pos(again, 0, Scale(184));
      } else {
        lv_obj_align(again, LV_ALIGN_BOTTOM_MID, 0, 0);
      }
      lv_obj_set_style_bg_color(again, Color(kAccent), 0);
      lv_obj_add_event_cb(again, CalculatorStart, LV_EVENT_CLICKED, nullptr);
      lv_obj_t *again_label =
          MakeLabel(again, "ROLL AGAIN", &lv_font_montserrat_14, kOnAccent);
      lv_obj_center(again_label);
    }
    return;
  }

  lv_obj_t *preset = lv_obj_create(calculator_page);
  lv_obj_set_size(preset, lv_pct(100), Scale(40));
  lv_obj_set_pos(preset, 0, Scale(36));
  lv_obj_set_style_bg_color(preset, Color(kAccent), 0);
  lv_obj_set_style_border_width(preset, 0, 0);
  lv_obj_set_style_radius(preset, Scale(8), 0);
  lv_obj_set_style_pad_all(preset, 0, 0);
  lv_obj_remove_flag(preset, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *preset_label =
      MakeLabel(preset, CalculatorPresetName(snapshot.config.preset),
                &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(preset_label);

  int y = Scale(84);
  char value[20];
  const auto add_number = [&](const char *label, int number,
                              CalculatorSetting setting) {
    std::snprintf(value, sizeof(value), "%d", number);
    AddCalculatorControl(calculator_page, y, label, value, setting);
    y += Scale(38);
  };
  if (snapshot.config.preset == CalculatorPreset::kD20Check) {
    add_number(landscape ? "MODIFIER" : "MOD", snapshot.config.modifier,
               CalculatorSetting::kModifier);
    std::snprintf(value, sizeof(value), snapshot.config.dc_enabled ? "DC %u"
                                                                  : "OFF",
                  snapshot.config.dc);
    AddCalculatorControl(calculator_page, y, "TARGET", value,
                         CalculatorSetting::kDcEnabled, true);
    y += Scale(38);
    if (snapshot.config.dc_enabled) {
      add_number(landscape ? "DC VALUE" : "DC", snapshot.config.dc,
                 CalculatorSetting::kDc);
    }
  } else if (snapshot.config.preset == CalculatorPreset::kAdvantage ||
             snapshot.config.preset == CalculatorPreset::kDisadvantage) {
    add_number(landscape ? "MODIFIER" : "MOD", snapshot.config.modifier,
               CalculatorSetting::kModifier);
  } else {
    AddCalculatorControl(calculator_page, y, "DIE",
                         CalculatorPoolDieName(snapshot.config.pool_sides),
                         CalculatorSetting::kPoolSides, true);
    y += Scale(38);
    add_number("ROLLS", snapshot.config.pool_count,
               CalculatorSetting::kPoolCount);
    if (snapshot.config.preset == CalculatorPreset::kSuccessPool) {
      add_number(landscape ? "SUCCESS ON" : "TARGET",
                 snapshot.config.threshold,
                 CalculatorSetting::kThreshold);
    } else if (snapshot.config.preset == CalculatorPreset::kKeepHighest ||
               snapshot.config.preset == CalculatorPreset::kKeepLowest) {
      add_number("KEEP", snapshot.config.keep_count,
                 CalculatorSetting::kKeepCount);
    } else {
      add_number(landscape ? "MODIFIER" : "MOD",
                 snapshot.config.modifier,
                 CalculatorSetting::kModifier);
      AddCalculatorControl(calculator_page, y,
                           landscape ? "CRITICAL" : "CRIT",
                           snapshot.config.critical ? "ON" : "OFF",
                           CalculatorSetting::kCritical, true);
      y += Scale(38);
    }
  }

  if (snapshot.status == CalculatorStatus::kError) {
    lv_obj_t *error =
        MakeLabel(calculator_page, snapshot.instruction,
                  &lv_font_montserrat_12, kDanger);
    lv_obj_set_width(error, lv_pct(100));
    lv_obj_set_pos(error, Scale(2),
                   std::min(y + Scale(2), Scale(242)));
    lv_label_set_long_mode(error, LV_LABEL_LONG_WRAP);
  }

  lv_obj_t *start = MakeButton(calculator_page);
  lv_obj_set_size(start, lv_pct(100), Scale(40));
  if (landscape) {
    lv_obj_set_pos(start, 0, y + Scale(6));
  } else {
    lv_obj_align(start, LV_ALIGN_BOTTOM_MID, 0, 0);
  }
  lv_obj_set_style_bg_color(start, Color(kSuccessBg), 0);
  lv_obj_add_event_cb(start, CalculatorStart, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *start_label =
      MakeLabel(start, "START ROUND", &lv_font_montserrat_14, kOnAccent);
  lv_obj_center(start_label);
}

void OpenCalculator(lv_event_t *) {
  if (!calculator_defaults_initialized) {
    const Snapshot snapshot = model->GetSnapshot(
        static_cast<uint64_t>(esp_timer_get_time() / 1000));
    if (snapshot.dice_count > 1) {
      model->AdjustCalculator(
          CalculatorSetting::kPoolCount,
          static_cast<int>(snapshot.dice_count) - 1);
    }
    calculator_defaults_initialized = true;
  }
  BuildCalculator();
  lv_obj_remove_flag(calculator_page, LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(calculator_page);
}

void TileGeometry(std::size_t count, bool landscape, int *columns, int *rows) {
  if (landscape) {
    *columns = count <= 1   ? 1
               : count <= 2 ? 2
               : count <= 4 ? 2
               : count <= 6 ? 3
                            : 4;
  } else {
    *columns = count <= 2 ? 1 : 2;
  }
  *rows = static_cast<int>((count + *columns - 1) / *columns);
}

void BuildDashboard(const Snapshot &snapshot, uint64_t now_ms) {
  lv_obj_clean(content);
  std::array<std::size_t, kMaxDice> active_indices{};
  std::size_t active_count = 0;
  for (std::size_t i = 0; i < snapshot.dice_count; ++i) {
    const Die &die = snapshot.dice[i];
    if (die.last_activity_ms != 0 &&
        now_ms - die.last_activity_ms <= kDieActiveMs) {
      active_indices[active_count++] = i;
    }
  }

  char count[12];
  std::snprintf(count, sizeof(count), "%u/%u",
                static_cast<unsigned>(active_count),
                static_cast<unsigned>(snapshot.dice_count));
  lv_label_set_text(count_label, count);

  const bool landscape = board::IsLandscape(orientation);
  const int width = lv_obj_get_width(content);
  const int height = lv_obj_get_height(content);
  int columns = 1;
  int rows = 1;
  TileGeometry(active_count == 0 ? 1 : active_count, landscape,
               &columns, &rows);
  const int gap = metrics.grid_gap;
  const int tile_width = (width - gap * (columns - 1)) / columns;
  const int tile_height = (height - gap * (rows - 1)) / rows;

  const char *mode = snapshot.aggregate_mode == AggregateMode::kSum ? "SUM"
                     : snapshot.aggregate_mode == AggregateMode::kHigh
                         ? "HIGH"
                         : "LOW";
  char mode_text[24];
  std::snprintf(mode_text, sizeof(mode_text), "%s >  %luR", mode,
                static_cast<unsigned long>(snapshot.aggregate_roll_count));
  lv_label_set_text(aggregate_mode, mode_text);
  char aggregate_text[24] = "-";
  if (snapshot.has_aggregate) {
    std::snprintf(aggregate_text, sizeof(aggregate_text), "%lld",
                  static_cast<long long>(snapshot.aggregate_value));
  }
  lv_label_set_text(aggregate_value, aggregate_text);

  if (active_count == 0) {
    lv_obj_t *empty = lv_obj_create(content);
    lv_obj_set_size(empty, tile_width, tile_height);
    StyleCard(empty, kButton);
    lv_obj_add_flag(empty, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(empty, OpenSettings, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *title =
        MakeLabel(empty, "NO ACTIVE DICE", &lv_font_montserrat_18, kText);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -Scale(32));
    char summary[40];
    std::snprintf(summary, sizeof(summary), "%u PAIRED  |  %u FOUND",
                  static_cast<unsigned>(snapshot.dice_count),
                  static_cast<unsigned>(snapshot.candidate_count));
    lv_obj_t *summary_label =
        MakeLabel(empty, summary, &lv_font_montserrat_12, kMuted);
    lv_obj_align(summary_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_t *hint = MakeLabel(empty, "HANDLE A DIE\nOR TAP TO PAIR",
                               &lv_font_montserrat_12, kMuted);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, Scale(32));
    return;
  }

  const uint32_t *accents = CurrentTheme().tile_accents;
  for (std::size_t i = 0; i < active_count; ++i) {
    const Die &die = snapshot.dice[active_indices[i]];
    const int column = static_cast<int>(i) % columns;
    const int row = static_cast<int>(i) / columns;
    lv_obj_t *tile = lv_obj_create(content);
    lv_obj_set_size(tile, tile_width, tile_height);
    lv_obj_set_pos(tile, column * (tile_width + gap),
                   row * (tile_height + gap));
    lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(
        tile, OpenHistory, LV_EVENT_CLICKED,
        reinterpret_cast<void *>(static_cast<uintptr_t>(die.pixel_id)));
    const bool stale =
        die.last_seen_ms == 0 || now_ms - die.last_seen_ms > kDieOfflineMs;
    const uint32_t state_color = StateColor(die.roll_state);
    StyleCard(tile, stale ? kStale : state_color);
    if (!stale) {
      lv_obj_set_style_bg_color(tile, Color(StateBackground(die.roll_state)),
                                0);
      lv_obj_set_style_border_width(tile, Scale(2), 0);
    }
    if (stale) {
      lv_obj_set_style_opa(tile, LV_OPA_60, 0);
    }

    lv_obj_t *type =
        MakeLabel(tile, pixels::DieTypeName(die.type), &lv_font_montserrat_14,
                  stale ? kMuted : accents[i]);
    lv_obj_align(type, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_update_layout(type);
    const bool narrow = lv_obj_get_width(type) + Scale(24) + Scale(4) >
                        tile_width - 2 * Scale(6);
    MakeBatteryIndicator(tile, die, stale, narrow);

    char value[8] = "-";
    if (die.has_roll) {
      std::snprintf(value, sizeof(value), "%d", die.last_roll);
    }
    // Pick the value font from the real pixel budget (card padding removed)
    // rather than via ResponsiveFont, which would upsize it again on dense
    // grids and run into the type label.
    const int budget = std::min(tile_height, tile_width) - 2 * Scale(6);
    const lv_font_t *value_font = budget >= 64   ? &lv_font_montserrat_48
                                  : budget >= 40 ? &lv_font_montserrat_32
                                                 : &lv_font_montserrat_24;
    const bool awaiting_roll =
        die.roll_state == pixels::RollState::kHandling ||
        die.roll_state == pixels::RollState::kRolling;
    lv_obj_t *roll =
        MakeLabel(tile, value, value_font, awaiting_roll ? kDimmed : kText);
    lv_obj_set_style_text_font(roll, value_font, 0);
    lv_obj_set_style_text_outline_stroke_color(roll, Color(kBackground), 0);
    lv_obj_set_style_text_outline_stroke_width(roll, 1, 0);
    lv_obj_set_style_text_outline_stroke_opa(roll, LV_OPA_COVER, 0);
    lv_obj_align(roll, LV_ALIGN_CENTER, 0, Scale(4));

    lv_obj_t *state_ring = lv_obj_create(tile);
    lv_obj_set_size(state_ring, Scale(12), Scale(12));
    lv_obj_set_style_radius(state_ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(state_ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(state_ring, Scale(3), 0);
    lv_obj_set_style_border_color(
        state_ring, Color(stale ? kStale : state_color), 0);
    lv_obj_set_style_pad_all(state_ring, 0, 0);
    lv_obj_remove_flag(state_ring, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(state_ring, LV_ALIGN_BOTTOM_LEFT, 0, 0);
  }

}

void Relayout() {
  UpdateMetrics();
  const bool landscape = board::IsLandscape(orientation);
  const int width = metrics.width;
  const int height = metrics.height;
  const int header_height = metrics.header_height;
  const int aggregate_size =
      landscape ? metrics.aggregate_landscape : metrics.aggregate_portrait;
  const int edge = metrics.edge;

  lv_obj_set_size(root, width, height);
  if (landscape) {
    lv_obj_set_size(content, width - aggregate_size - Scale(12),
                    height - header_height - edge);
    lv_obj_set_pos(content, Scale(6), header_height);
    lv_obj_set_size(aggregate, aggregate_size - Scale(6),
                    height - header_height - edge);
    lv_obj_set_pos(aggregate, width - aggregate_size, header_height);
    lv_obj_set_size(aggregate_clear, Scale(52), Scale(22));
    lv_obj_align(aggregate_mode, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_align(aggregate_value, LV_ALIGN_CENTER, 0, 0);
    lv_obj_align(aggregate_clear, LV_ALIGN_BOTTOM_MID, 0, 0);
  } else {
    lv_obj_set_size(content, width - edge * 2,
                    height - header_height - aggregate_size - Scale(12));
    lv_obj_set_pos(content, edge, header_height);
    lv_obj_set_size(aggregate, width - edge * 2, aggregate_size - Scale(4));
    lv_obj_set_pos(aggregate, edge, height - aggregate_size);
    lv_obj_set_size(aggregate_clear, Scale(42), Scale(48));
    lv_obj_align(aggregate_mode, LV_ALIGN_TOP_LEFT, Scale(2), 0);
    lv_obj_align(aggregate_value, LV_ALIGN_BOTTOM_LEFT, Scale(4), Scale(2));
    lv_obj_align(aggregate_clear, LV_ALIGN_RIGHT_MID, 0, 0);
  }
  rendered_revision = 0;
}

lv_obj_t *MakePlainBox(lv_obj_t *parent) {
  lv_obj_t *box = lv_obj_create(parent);
  lv_obj_set_style_border_width(box, 0, 0);
  lv_obj_set_style_pad_all(box, 0, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
  return box;
}

void BuildHeaderBattery(lv_obj_t *parent) {
  battery_bolt = MakeLabel(parent, LV_SYMBOL_CHARGE, &lv_font_montserrat_12,
                           kSuccess);
  lv_obj_add_flag(battery_bolt, LV_OBJ_FLAG_HIDDEN);

  lv_obj_t *gauge = MakePlainBox(parent);
  lv_obj_set_size(gauge, Scale(23), Scale(11));
  lv_obj_set_style_bg_opa(gauge, LV_OPA_TRANSP, 0);

  battery_body = MakePlainBox(gauge);
  lv_obj_set_size(battery_body, Scale(20), Scale(11));
  lv_obj_align(battery_body, LV_ALIGN_LEFT_MID, 0, 0);
  lv_obj_set_style_bg_opa(battery_body, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(battery_body, Scale(1), 0);
  lv_obj_set_style_border_color(battery_body, Color(kMuted), 0);
  lv_obj_set_style_radius(battery_body, Scale(2), 0);

  battery_fill = MakePlainBox(battery_body);
  lv_obj_set_size(battery_fill, Scale(1), Scale(7));
  lv_obj_align(battery_fill, LV_ALIGN_LEFT_MID, Scale(1), 0);
  lv_obj_set_style_bg_color(battery_fill, Color(kMuted), 0);
  lv_obj_set_style_bg_opa(battery_fill, LV_OPA_TRANSP, 0);
  lv_obj_set_style_radius(battery_fill, Scale(1), 0);

  battery_terminal = MakePlainBox(gauge);
  lv_obj_set_size(battery_terminal, Scale(3), Scale(6));
  lv_obj_align(battery_terminal, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_set_style_bg_color(battery_terminal, Color(kMuted), 0);
  lv_obj_set_style_radius(battery_terminal, Scale(1), 0);
}

void UpdateHeaderBattery() {
  if (battery_body == nullptr) {
    return;
  }
  const BatteryStatus battery = GetBatteryStatus();
  if (battery.valid == rendered_battery_valid &&
      battery.percent == rendered_battery_percent &&
      battery.external_power == rendered_battery_usb) {
    return;
  }
  rendered_battery_valid = battery.valid;
  rendered_battery_percent = battery.percent;
  rendered_battery_usb = battery.external_power;
  const uint32_t color = !battery.valid    ? kDimmed
                         : battery.external_power ? kSuccess
                         : battery.low       ? kDanger
                         : battery.percent <= 25 ? kWarning
                                                 : kMuted;
  lv_obj_set_style_border_color(battery_body, Color(color), 0);
  lv_obj_set_style_bg_color(battery_terminal, Color(color), 0);
  lv_obj_set_style_bg_color(battery_fill, Color(color), 0);
  const int percent = battery.valid ? std::clamp(battery.percent, 0, 100) : 0;
  const int fill_width = (Scale(16) * percent + 99) / 100;
  lv_obj_set_width(battery_fill, std::max(fill_width, Scale(1)));
  lv_obj_set_style_bg_opa(battery_fill,
                          percent == 0 ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
  if (battery.external_power) {
    lv_obj_remove_flag(battery_bolt, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(battery_bolt, LV_OBJ_FLAG_HIDDEN);
  }
}

// Hides the title when the status cluster (NET, bolt, gauge, count, cog)
// would run into it in portrait.
void FitHeaderTitle() {
  if (header_title == nullptr || header_right == nullptr) {
    return;
  }
  lv_obj_update_layout(header_right);
  const int title_end = lv_obj_get_x(header_title) +
                        lv_obj_get_width(header_title) + Scale(6);
  if (lv_obj_get_x(header_right) < title_end) {
    lv_obj_add_flag(header_title, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(header_title, LV_OBJ_FLAG_HIDDEN);
  }
}

void UiTimer(lv_timer_t *) {
  const uint64_t now_ms = static_cast<uint64_t>(esp_timer_get_time() / 1000);
  if (IsPowerOffPending()) {
    // Power off started outside the UI (e.g. critical battery).
    if (power_overlay == nullptr) {
      ShowPowerOffOverlay(PowerOffReason());
    }
    return;
  }
  UpdateHeaderBattery();
  const NetworkStatus network_status = GetWebNetworkStatus();
  const char *short_status =
      network_status == NetworkStatus::kConnected  ? "NET"
      : network_status == NetworkStatus::kConnecting ? "..."
      : network_status == NetworkStatus::kAccessPoint ? "AP"
                                                     : "OFF";
  lv_label_set_text(network_status_label, short_status);
  if (network_status == NetworkStatus::kOff) {
    lv_obj_add_flag(network_status_label, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_remove_flag(network_status_label, LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_set_style_text_color(
      network_status_label,
      Color(network_status == NetworkStatus::kConnected
                ? kSuccess
                : network_status == NetworkStatus::kConnecting
                      ? kWarning
                      : network_status == NetworkStatus::kAccessPoint
                            ? kInfo
                            : kMuted),
      0);
  FitHeaderTitle();
  const Snapshot snapshot = model->GetSnapshot(now_ms);
  const bool model_changed = snapshot.revision != rendered_revision;
  if (model_changed || lv_display_get_inactive_time(nullptr) < 500) {
    last_activity_ms = now_ms;
  } else if (IsPowerOffSupported() && !IsPowerOffPending() &&
             IdleSleepMinutes() != 0 && !GetBatteryStatus().external_power &&
             now_ms - last_activity_ms >=
                 static_cast<uint64_t>(IdleSleepMinutes()) * 60000ULL) {
    ESP_LOGI(kTag, "Idle for %u min; powering off", IdleSleepMinutes());
    BeginPowerOff("Sleeping");
    return;
  }
  const uint16_t dashboard_time_signature =
      DashboardTimeSignature(snapshot, now_ms);
  if (model_changed ||
      dashboard_time_signature != rendered_dashboard_time_signature) {
    BuildDashboard(snapshot, now_ms);
    rendered_revision = snapshot.revision;
    rendered_dashboard_time_signature = dashboard_time_signature;
  }
  if (ThemeRevision() != rendered_theme_revision) {
    // Theme changed from the web UI; rebuild in place.
    const bool settings_open =
        !lv_obj_has_flag(settings_page, LV_OBJ_FLAG_HIDDEN);
    BuildScreen();
    if (settings_open) {
      OpenSettings(nullptr);
    }
    return;
  }
  if (!lv_obj_has_flag(settings_page, LV_OBJ_FLAG_HIDDEN)) {
    const BatteryStatus battery = GetBatteryStatus();
    const int battery_percent = battery.valid ? battery.percent : -1;
    if (network_status != rendered_settings_network_status ||
        battery_percent != rendered_settings_battery_percent ||
        IdleSleepMinutes() != rendered_settings_sleep_minutes) {
      BuildSettings();
    }
  }
  if (!lv_obj_has_flag(dice_page, LV_OBJ_FLAG_HIDDEN) &&
      PairingSignature(snapshot) != rendered_pairing_signature) {
    BuildDicePage(snapshot);
  }
  if (!lv_obj_has_flag(history_page, LV_OBJ_FLAG_HIDDEN)) {
    const RollHistory history = model->GetRollHistory(history_pixel_id);
    const uint64_t newest_timestamp =
        history.count == 0 ? 0 : history.events[0].timestamp_ms;
    if (history.count != rendered_history_count ||
        newest_timestamp != rendered_history_timestamp) {
      BuildHistory(history_pixel_id, snapshot, history, now_ms);
    }
  }
  if (!lv_obj_has_flag(stats_page, LV_OBJ_FLAG_HIDDEN)) {
    UpdateStatsStatus(FindSnapshotDie(snapshot, history_pixel_id));
  }
  if (!lv_obj_has_flag(calculator_page, LV_OBJ_FLAG_HIDDEN) &&
      snapshot.revision != rendered_calculator_revision) {
    BuildCalculator();
  }
}

void OrientationTask(void *) {
  board::Orientation candidate = orientation;
  int stable_samples = 0;
  bool logged_first_sample = false;
  if (!board::GetCapabilities().has_imu) {
    vTaskDelete(nullptr);
    return;
  }
  while (true) {
    int16_t x = 0;
    int16_t y = 0;
    int16_t z = 0;
    if (board::ReadAcceleration(hardware, &x, &y, &z)) {
      const board::Orientation detected =
          board::DetectOrientation(x, y, orientation);
      if (!logged_first_sample) {
        ESP_LOGI(kTag, "IMU acceleration x=%d y=%d z=%d orientation=%u", x, y,
                 z, static_cast<unsigned>(detected));
        logged_first_sample = true;
      }
      if (detected == candidate) {
        ++stable_samples;
      } else {
        candidate = detected;
        stable_samples = 1;
      }
#ifdef PIXELS_DEV_TOOLS
      if (orientation_locked) {
        candidate = orientation;
      }
#endif
      if (candidate != orientation && stable_samples >= 8 &&
          lvgl_port_lock(1000)) {
        orientation = candidate;
        ESP_LOGI(kTag, "Display orientation changed to %u (x=%d y=%d z=%d)",
                 static_cast<unsigned>(orientation), x, y, z);
        board::SetOrientation(hardware, orientation);
        Relayout();
        if (!lv_obj_has_flag(calculator_page, LV_OBJ_FLAG_HIDDEN)) {
          BuildCalculator();
        }
        lvgl_port_unlock();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void BuildScreen() {
  root = lv_screen_active();
  lv_obj_clean(root);
  power_overlay = nullptr;
  reset_dialog = nullptr;
  battery_body = battery_fill = battery_terminal = battery_bolt = nullptr;
  rendered_battery_percent = -1;
  rendered_theme_revision = ThemeRevision();
  rendered_pairing_signature = 0;
  rendered_history_count = 0;
  rendered_calculator_revision = 0;
  lv_obj_set_style_bg_color(root, Color(kBackground), 0);
  lv_obj_set_style_border_width(root, 0, 0);
  lv_obj_set_style_pad_all(root, 0, 0);

  header_title = MakeLabel(root, "PIXELS", &lv_font_montserrat_14, kText);
  lv_obj_set_pos(header_title, Scale(8), Scale(6));

  // Right-hand header cluster: [NET] [bolt][battery] [count] [cog].
  header_right = MakePlainBox(root);
  lv_obj_set_size(header_right, LV_SIZE_CONTENT, metrics.header_height);
  lv_obj_align(header_right, LV_ALIGN_TOP_RIGHT, -Scale(2), 0);
  lv_obj_set_style_bg_opa(header_right, LV_OPA_TRANSP, 0);
  lv_obj_set_flex_flow(header_right, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(header_right, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(header_right, Scale(8), 0);

  network_status_label =
      MakeLabel(header_right, "", &lv_font_montserrat_12, kMuted);
  lv_obj_add_flag(network_status_label, LV_OBJ_FLAG_HIDDEN);
  if (IsBatterySupported()) {
    BuildHeaderBattery(header_right);
  }
  count_label = MakeLabel(header_right, "0/0", &lv_font_montserrat_12, kMuted);
  lv_obj_t *pair_button = MakeButton(header_right);
  lv_obj_set_size(pair_button, Scale(42), Scale(26));
  lv_obj_set_style_bg_color(pair_button, Color(kButton), 0);
  lv_obj_add_event_cb(pair_button, OpenSettings, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *cog = MakeMenuLabel(pair_button, LV_SYMBOL_SETTINGS,
                                &lv_font_montserrat_14, kOnAccent);
  lv_obj_center(cog);

  content = lv_obj_create(root);
  lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(content, 0, 0);
  lv_obj_set_style_pad_all(content, 0, 0);

  aggregate = lv_obj_create(root);
  lv_obj_set_style_bg_color(aggregate, Color(kAccent), 0);
  lv_obj_set_style_border_width(aggregate, 0, 0);
  lv_obj_set_style_radius(aggregate, Scale(10), 0);
  lv_obj_set_style_pad_all(aggregate, Scale(6), 0);
  lv_obj_add_flag(aggregate, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(aggregate, AggregateClicked, LV_EVENT_SHORT_CLICKED,
                      nullptr);
  lv_obj_add_event_cb(aggregate, AggregatePressTracker, LV_EVENT_ALL, nullptr);
  aggregate_mode =
      MakeLabel(aggregate, "SUM  >", &lv_font_montserrat_14, kAccentText);
  lv_obj_align(aggregate_mode, LV_ALIGN_TOP_MID, 0, 0);
  aggregate_value = MakeLabel(aggregate, "-", &lv_font_montserrat_32, kOnAccent);
  lv_obj_align(aggregate_value, LV_ALIGN_CENTER, 0, Scale(2));
  aggregate_clear = MakeButton(aggregate);
  lv_obj_set_size(aggregate_clear, Scale(52), Scale(22));
  lv_obj_align(aggregate_clear, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_bg_color(aggregate_clear, Color(kDangerBg), 0);
  lv_obj_add_event_cb(aggregate_clear, AggregateCleared, LV_EVENT_CLICKED,
                      nullptr);
  lv_obj_t *clear_label =
      MakeLabel(aggregate_clear, "CLR", &lv_font_montserrat_12, kOnAccent);
  lv_obj_center(clear_label);

  settings_page = lv_obj_create(root);
  lv_obj_set_size(settings_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(settings_page, 0, 0);
  lv_obj_add_flag(settings_page, LV_OBJ_FLAG_HIDDEN);

  dice_page = lv_obj_create(root);
  lv_obj_set_size(dice_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(dice_page, 0, 0);
  lv_obj_add_flag(dice_page, LV_OBJ_FLAG_HIDDEN);

  history_page = lv_obj_create(root);
  lv_obj_set_size(history_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(history_page, 0, 0);
  lv_obj_add_flag(history_page, LV_OBJ_FLAG_HIDDEN);

  stats_page = lv_obj_create(root);
  lv_obj_set_size(stats_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(stats_page, 0, 0);
  lv_obj_add_flag(stats_page, LV_OBJ_FLAG_HIDDEN);

  calculator_page = lv_obj_create(root);
  lv_obj_set_size(calculator_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(calculator_page, 0, 0);
  lv_obj_add_flag(calculator_page, LV_OBJ_FLAG_HIDDEN);

  mode_page = lv_obj_create(root);
  lv_obj_set_size(mode_page, lv_pct(100), lv_pct(100));
  lv_obj_set_pos(mode_page, 0, 0);
  lv_obj_add_flag(mode_page, LV_OBJ_FLAG_HIDDEN);

  Relayout();
}

// Tears down and rebuilds every widget so a new theme applies everywhere,
// then returns to the settings page.
void RebuildScreen() {
  BuildScreen();
  OpenSettings(nullptr);
}

} // namespace

#ifdef PIXELS_DEV_TOOLS
void SetUiOrientation(board::Orientation forced) {
  if (!lvgl_port_lock(1000)) {
    return;
  }
  orientation_locked = true;
  orientation = forced;
  board::SetOrientation(hardware, orientation);
  Relayout();
  if (!lv_obj_has_flag(calculator_page, LV_OBJ_FLAG_HIDDEN)) {
    BuildCalculator();
  }
  lvgl_port_unlock();
}
#endif

esp_err_t StartUi(board::Hardware *board_hardware, DiceModel *dice_model) {
  hardware = board_hardware;
  model = dice_model;
  UpdateMetrics();

  if (!lvgl_port_lock(1000)) {
    return ESP_ERR_TIMEOUT;
  }
  board::SetOrientation(hardware, orientation);
  BuildScreen();
  last_activity_ms = static_cast<uint64_t>(esp_timer_get_time() / 1000);
  lv_timer_create(UiTimer, 250, nullptr);
  lvgl_port_unlock();

  if (board::GetCapabilities().has_imu) {
    xTaskCreate(OrientationTask, "orientation", 3072, nullptr, 3, nullptr);
  }
  return ESP_OK;
}

} // namespace app
