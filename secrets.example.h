#pragma once

// Template for secrets.h. Copy this file to secrets.h (which git ignores) and fill in your values:
//   cp secrets.example.h secrets.h

// Wi-Fi network the sleeve joins
#define SECRET_WIFI_SSID "your-wifi-name"
#define SECRET_WIFI_PASS "your-wifi-password"

// Google Apps Script web app that receives the Sheets uploads.
// Leave it empty ("") to turn off Sheets logging.
#define SECRET_GOOGLE_SHEETS_URL ""
