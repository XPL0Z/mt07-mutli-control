// WiFi access point and web app. The server runs in its own task, so that a
// slow phone never delays the servo or the jam detection.
#pragma once

#include <PlateStatus.h>

void webBegin();

// Called from loop(): shares the current state with the server task.
void webPublish(const PlateStatus &status);

// Called from loop(): returns true once per position asked by the phone.
bool webTakeRequest(bool &visible);
