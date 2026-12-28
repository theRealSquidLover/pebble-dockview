#include "phone.h"

#include "settings.h"

static PhoneSettingsHandler s_handler;

static int prv_int(DictionaryIterator *message, uint32_t key) {
  const Tuple *tuple = dict_find(message, key);
  return tuple ? tuple->value->int32 : -1;
}

// Tells the phone the current settings, so that its page shows them.
static void prv_send_settings(void) {
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) != APP_MSG_OK) {
    return;  // The phone asks again the next time the clock opens.
  }
  dict_write_int32(message, MESSAGE_KEY_Font, settings_font());
  dict_write_int32(message, MESSAGE_KEY_ReturnMinutes, settings_return_minutes());
  app_message_outbox_send();
}

static void prv_received(DictionaryIterator *message, void *context) {
  if (dict_find(message, MESSAGE_KEY_RequestSettings)) {
    prv_send_settings();
    return;
  }
  s_handler(prv_int(message, MESSAGE_KEY_Font), prv_int(message, MESSAGE_KEY_ReturnMinutes));
}

void phone_init(PhoneSettingsHandler handler) {
  s_handler = handler;
  app_message_register_inbox_received(prv_received);
  app_message_open(64, 64);
}
