// State of the plate as sent to the phone. No Arduino dependency.
#pragma once

#include <cstddef>
#include <cstdio>

#include "PlateController.h"

struct PlateStatus {
  PlateState state;
  bool targetVisible;
  bool magnet;
  bool servo;
};

constexpr size_t PLATE_JSON_SIZE = 96;

inline const char *plateStateKey(PlateState state) {
  switch (state) {
    case PlateState::Moving: return "moving";
    case PlateState::Visible: return "visible";
    case PlateState::Hidden: return "hidden";
    case PlateState::Jammed: return "jammed";
  }
  return "";
}

inline void plateStatusToJson(const PlateStatus &status, char (&out)[PLATE_JSON_SIZE]) {
  const auto text = [](bool value) { return value ? "true" : "false"; };
  snprintf(out, sizeof(out), "{\"state\":\"%s\",\"targetVisible\":%s,\"magnet\":%s,\"servo\":%s}",
           plateStateKey(status.state), text(status.targetVisible), text(status.magnet),
           text(status.servo));
}
