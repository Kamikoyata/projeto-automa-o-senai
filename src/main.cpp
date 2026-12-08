#include <Arduino.h>
#include <ConectividadeESP32.h>
#include <ArduinoJson.h>
#include <time.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <LiquidCrystal_I2C.h>
#include <Botao.h>
#include <WiFi.h>
#include <HTTPClient.h>

//colocar tudo no git

const char *nomeRedeWiFi = "SENAI EDUCACIONAL";
const char *senhaRedeWiFi = "info@134";
const char *enderecoApiClima = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

#define DHTPIN 4 
#define DHTTYPE DHT22
#define pinLedVermelho 13
#define pinLedVerde 14 
#define pinBtnDesliga 15




LiquidCrystal_I2C lcd(0x27, 20, 4);
DHT sensor (DHTPIN,DHTTYPE);
Botao btnDesliga (pinBtnDesliga);


void MensagemLCDTemp_Servidores(float, float, String);

void setup()
{
  Serial.begin(115200);
 
  pinMode (pinLedVermelho,OUTPUT);
  pinMode(pinLedVerde,OUTPUT);
  
  btnDesliga.iniciar();
  sensor.begin();
  lcd.init();
  lcd.backlight();
  WiFi.begin(nomeRedeWiFi, senhaRedeWiFi);

  Serial.print("\n\rIniciando conexão WiFi. . . \n\r");
  lcd.setCursor(0,1);
   lcd.print("Iniciando conexão WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print("#");
    delay(500);
  }

  Serial.print("\n\rConectado com sucesso!\n\r");
  lcd.setCursor(0,1);
  lcd.print("Conectado com sucesso!");
  Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());
  Serial.printf("Endereço MAC: %s\n\r", WiFi.macAddress().c_str());



}

void loop()
{

  float umidade = sensor.readHumidity();
  float temperatura = sensor.readTemperature();
static String status = "Ok";
const uint32_t intervaloEnvio_ms = 3000;
static int ultimoEnvio_ms;

 if (isnan(umidade) || isnan(temperatura)) {
    Serial.println("Falha ao ler do sensor DHT!");
    lcd.setCursor(0,0);
    lcd.print("Falha ao ler sensor!");
    return;
  }
  else if (millis() - ultimoEnvio_ms > intervaloEnvio_ms )
  {
    ultimoEnvio_ms = millis();
    MensagemLCDTemp_Servidores(umidade, temperatura, status);
   
  }
}


void MensagemLCDTemp_Servidores(float umidade, float temperatura, String status)
{
lcd.setCursor(0,0);
lcd.printf("%.1f /%.1f (%s) ", temperatura, umidade, status.c_str());
Serial.printf("%.1f /%.1f (%s) ", temperatura, umidade, status.c_str());
}