#pragma once

#include <cJSON.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace mqtt {

struct Command {
  int channel;
  int value;
};

inline bool parseCommand(const char *payload, size_t size, int maxChannel, Command &command) {
  char text[129];
  if (size == 0 || size >= sizeof(text) || std::memchr(payload, '\0', size)) {
    return false;
  }
  std::memcpy(text, payload, size);
  text[size] = '\0';

  cJSON *root = cJSON_ParseWithLengthOpts(text, size + 1, nullptr, true);
  const cJSON *channel = cJSON_GetObjectItemCaseSensitive(root, "channel");
  const cJSON *value = cJSON_GetObjectItemCaseSensitive(root, "value");
  const bool valid = cJSON_IsObject(root) && cJSON_GetArraySize(root) == 2 &&
                     cJSON_IsNumber(channel) && cJSON_IsNumber(value) &&
                     channel->valuedouble == channel->valueint && value->valuedouble == value->valueint &&
                     channel->valueint >= 1 && channel->valueint <= maxChannel &&
                     value->valueint >= 0 && value->valueint <= 255;
  if (valid) {
    command = {channel->valueint, value->valueint};
  }
  cJSON_Delete(root);
  return valid;
}
}  // namespace mqtt
