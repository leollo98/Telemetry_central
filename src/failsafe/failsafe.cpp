#include <failsafe/failsafe.h>


void espRestartSafe(){
  for (uint8_t i = 0; i < 50; i++)
  {
    ArduinoOTA.handle();
    delay(25);
  }
  esp_restart();
}

void ArduinoOTAInit() {
  ArduinoOTA
      .onStart([]() {
        update = true;
        stopServer();
        ui_update_begin();
        ui_loop();
        Serial.println("[OTA] Tela de atualizacao exibida");

        String type;
        if (ArduinoOTA.getCommand() == U_FLASH)
          type = "sketch";
        else // U_SPIFFS
          type = "filesystem";

        // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS
        // using SPIFFS.end()
        Serial.println("Start updating " + type);
      })
      .onEnd([]() { Serial.println("\nEnd"); })
      .onProgress([](unsigned int progress, unsigned int total) {
        const uint8_t percent = total == 0 ? 0 : (progress * 100ULL) / total;
        Serial.printf("Progress: %u%%\r", percent);
        ui_update_progress(percent);
        // ArduinoOTA.handle() permanece ocupado durante a gravação; atualize
        // o LVGL aqui para que a porcentagem apareça durante a transferência.
        ui_loop();
      })
      .onError([](ota_error_t error) {
        Serial.printf("Error[%u]: ", error);
        const bool server_was_stopped = update;
        const char* message = "Falha desconhecida na atualizacao OTA";
        if (error == OTA_AUTH_ERROR) message = "Autenticacao OTA falhou";
        else if (error == OTA_BEGIN_ERROR) message = "Inicio da OTA falhou";
        else if (error == OTA_CONNECT_ERROR) message = "Conexao OTA falhou";
        else if (error == OTA_RECEIVE_ERROR) message = "Recebimento OTA falhou";
        else if (error == OTA_END_ERROR) message = "Finalizacao OTA falhou";
        Serial.println(message);
        ui_update_error(message);
        for (uint16_t i = 0; i < 600; ++i) {
          ui_loop();
          delay(5);
        }
        ui_update_finish_error();
        if (server_was_stopped) {
          serverSetup();
        }
        update = false;
      });
  ArduinoOTA.begin();
}
