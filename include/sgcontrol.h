#ifndef ESPALTHERMA_SGCONTROL_H
#define ESPALTHERMA_SGCONTROL_H
#include "sgtimeout.h"

// Main loop / MQTT callback only. GPIO and publication stay on their existing owner task.
static SgCommandTimeout sgCommandTimeout;

static bool applySgMode(uint8_t mode, uint64_t now)
{
  if (!smartGridConfigured())
    return false;
  // GPIO pins or the M5Stack 4-Relay (mqtt.h); a failed I2C write leaves the mode and the timeout as they were
  if (!setSmartGridRelays(mode & 2, mode & 1))
  {
    mqttSerial.println("Smart Grid relay I2C write failed");
    return false;
  }
  sgMode = mode;
  sgCommandTimeout.accepted(mode, now);
  return true;
}

void callbackSg(byte *payload, unsigned int length)
{
  uint8_t mode;
  if (!sgCommandMode(payload, length, mode))
  {
    mqttSerial.printf("Invalid Smart Grid command (%u bytes)\n", length);
    return;
  }
  if (!applySgMode(mode, esp_timer_get_time() / 1000))
    return;
  static const char *const names[] = {"Normal operation", "Forced OFF", "Recommended ON", "Forced ON"};
  mqttSerial.printf("Set SG mode to %u - %s\n", (unsigned)mode, names[mode]);
  publishSgState();
}

// Runs even when MQTT is disconnected. Only a valid received SG command renews the interval.
void sgTimeoutLoop()
{
  if (!smartGridConfigured())
  {
    sgCommandTimeout.cancel();
    return;
  }
  if (sgMode == 0 || config.sgTimeoutSeconds == 0)
    return;
  sgCommandTimeout.configure(config.sgTimeoutSeconds);
  uint64_t now = esp_timer_get_time() / 1000;
  if (!sgCommandTimeout.takeExpired(now))
    return;
  auto age = (unsigned long long)sgCommandTimeout.ageSeconds(now);
  static bool retryReported = false;
  if (!applySgMode(0, now))
  {
    // The 4-Relay did not answer: the relays are still forced, so try again shortly (at most every 10 s)
    const uint64_t timeoutMs = (uint64_t)config.sgTimeoutSeconds * 1000;
    const uint64_t retryMs = timeoutMs < 10000 ? timeoutMs : 10000;
    sgCommandTimeout.accepted(sgMode, now - (timeoutMs - retryMs));
    if (!retryReported)
      eventAddf("Smart Grid timeout: relay write failed after %llu s without command, retrying", age);
    retryReported = true;
    return;
  }
  retryReported = false;
  mqttSerial.printf("Smart Grid: normal operation after %llu s without a command\n", age);
  eventAddf("Smart Grid timeout: normal operation after %llu s without command", age);
  publishSgState();
}
#endif
