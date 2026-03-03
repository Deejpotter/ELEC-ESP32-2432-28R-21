
// /* WebSocket Related Includes */
// #include <WiFi.h>              // For connecting to the WiFi network.
// #include <AsyncTCP.h>          // For the TCP connection to the WebSocket.
// #include <ESPAsyncWebServer.h> // For hosting the control interface.
// #include <ESPmDNS.h>           // For resolving a custom hostname to the IP address.
// 
// /**
//  * --------- Server Configuration ---------
//  * Setting up the web server and WebSocket instances
//  */
// // Define the keys to be stored in the preferences as well as the local copies of the values for runtime use.
// const char *PREF_WIFI_NAMESPACE = "network"; // Namespace for the network settings
// const char *PREF_SSID_KEY = "NetComm 1228";  // Key for stored SSID
// const char *PREF_PASS_KEY = "mshadows93";    // Key for stored password
// String wifi_ssid;                            // Local copy of the SSID for runtime use. Keep in sync with preferences if changed.
// String wifi_password;                        // The local copy of the password for runtime use. Keep in sync with preferences if changed.
// 
// AsyncWebServer server(80); // Create web server instance on port 80 to host the control interface.
// AsyncWebSocket ws("/ws");  // Handles real-time updates between ESP32 and browser.
// MDNSResponder mdns;
// const char *MDNS_NAME = "actuator";
// 
// /**
//  * Updates the WiFi status label on the UI
//  * This function provides a simple way to show the current WiFi connection state
//  * @param connected Boolean indicating if WiFi is connected
//  */
// void updateWiFiLabel(bool connected)
// {
//   if (connected)
//   {
//     lv_label_set_text(ui_WifiLabel, "WiFi On");
//   }
//   else
//   {
//     lv_label_set_text(ui_WifiLabel, "WiFi Off");
//   }
// }
// 
// /**
//  * Initialises the WiFi connection and sets up the web server.
//  * This function is called from the setup function to connect to the WiFi network and start the web server.
//  */
// void initWiFi()
// {
//   preferences.begin(PREF_WIFI_NAMESPACE, false);
// 
//   // Try to get stored credentials.
//   String stored_ssid = preferences.getString(PREF_SSID_KEY, "");
//   String stored_pass = preferences.getString(PREF_PASS_KEY, "");
// 
//   // If there are stored credentials, use them.
//   wifi_ssid = stored_ssid;
//   wifi_password = stored_pass;
// 
//   // Show connecting status on screen.
//   lv_obj_t *status_label = lv_label_create(lv_scr_act());
//   lv_label_set_text(status_label, "Connecting to WiFi...");
//   lv_obj_align(status_label, LV_ALIGN_TOP_LEFT, 10, 10);
// 
//   // Start the WiFi connection using the stored credentials.
//   // c_str() is used to convert the String to a char array which is required by the WiFi library.
//   WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
// 
//   // Start a loop to wait for the WiFi connection to be established.
//   int attempts = 0;
//   while (WiFi.status() != WL_CONNECTED && attempts < 20)
//   {
//     delay(500);
//     attempts++;
//   }
// 
//   // Check if the WiFi connection was successful.
//   // WL_CONNECTED is an enum value from the WiFi library that indicates the connection status.
//   if (WiFi.status() == WL_CONNECTED)
//   {
//     // Initialize mDNS responder
//     if (!MDNS.begin(MDNS_NAME))
//     {
//       Serial.println("Error setting up MDNS responder!");
//       // Fallback to IP
//       String ip = WiFi.localIP().toString();
//       lv_label_set_text(status_label, ip.c_str());
//     }
//     else
//     {
//       // Add service to mDNS
//       MDNS.addService("http", "tcp", 80);
// 
//       // Update UI with mDNS name
//       lv_label_set_text(status_label, (String(MDNS_NAME) + ".local").c_str());
//     }
//     // Update WiFi status label
//     updateWiFiLabel(true);
//   }
//   else
//   {
//     lv_label_set_text(status_label, "WiFi Connection Failed!");
//     updateWiFiLabel(false);
//   }
// 
//   // Basic web server setup.
//   server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
//             {
//         String html = "<html><body>";
//         html += "<h1>Actuator Controller</h1>";
//         html += "<p>Status: " + String(stepper.moving() ? "Moving" : "Stopped") + "</p>";
//         html += "<p>Position: " + String(stepper.currentPosition()) + "</p>";
//         html += "</body></html>";
//         request->send(200, "text/html", html); });
// 
//   // Start the server.
//   server.begin();
// }
// 
// 
// void setup()
// {
// 
//   // Set up the WiFi connection.
//   initWiFi();
// }
// 
// void loop()
// {
// 
//   // Start the loop to check the WiFi connection status and reconnect if needed.
//   static unsigned long lastWiFiCheck = 0;
//   if (millis() - lastWiFiCheck > 30000)
//   { // Check every 30 seconds
//     bool currentlyConnected = (WiFi.status() == WL_CONNECTED);
//     updateWiFiLabel(currentlyConnected);
// 
//     if (!currentlyConnected)
//     {
//       WiFi.begin(wifi_ssid.c_str(), wifi_password.c_str());
//     }
//     lastWiFiCheck = millis();
//   }
// }