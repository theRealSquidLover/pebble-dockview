// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "phone.h"

#include "settings.h"
#include "../../common/messages.h"

static PhoneSettingsHandler s_handler;

static int prv_int(DictionaryIterator *message, uint32_t key) {
  const Tuple *tuple = dict_find(message, key);
  return tuple ? tuple->value->int32 : -1;
}

// Tells the phone the current settings, so that its page shows them.
static void prv_send_settings(bool reset_done) {
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) != APP_MSG_OK) {
    return;  // The phone asks again the next time the clock opens.
  }
  const bool ok =
      dict_write_int32(message, MESSAGE_KEY_Font, settings_font()) == DICT_OK &&
      dict_write_int32(message, MESSAGE_KEY_ReturnMinutes, settings_return_minutes()) == DICT_OK &&
      dict_write_int32(message, MESSAGE_KEY_WorkerRunning, app_worker_is_running()) == DICT_OK &&
      dict_write_int32(message, MESSAGE_KEY_LightMode, settings_light_mode()) == DICT_OK &&
      (!reset_done || dict_write_int32(message, MESSAGE_KEY_ResetHistory, 1) == DICT_OK);
  if (!ok) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "app: settings outbox full");
    return;
  }
  app_message_outbox_send();
}

void phone_confirm_reset(void) {
  prv_send_settings(true);
}

static void prv_received(DictionaryIterator *message, void *context) {
  if (dict_find(message, MESSAGE_KEY_RequestSettings)) {
    prv_send_settings(false);
    return;
  }
  const int font = prv_int(message, MESSAGE_KEY_Font);
  const int minutes = prv_int(message, MESSAGE_KEY_ReturnMinutes);
  const int light = prv_int(message, MESSAGE_KEY_LightMode);
  if (font >= 0 || minutes >= 0 || light >= 0) s_handler(font, minutes, light);
  if (prv_int(message, MESSAGE_KEY_ResetHistory) == 1) {
    if (app_worker_is_running()) {
      AppWorkerMessage request = { 0 };
      app_worker_send_message(MessageResetHistory, &request);
    } else {
      prv_send_settings(false);
    }
  } else {
    prv_send_settings(false);
  }
}

void phone_init(PhoneSettingsHandler handler) {
  s_handler = handler;
  app_message_register_inbox_received(prv_received);
  app_message_open(128, 128);
}
