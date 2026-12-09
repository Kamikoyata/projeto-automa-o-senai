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

const char *nomeRedeWiFi = "SENAI EDUCACIONAL";
const char *senhaRedeWiFi = "info@134";
const char *enderecoApiClima = "https://wttr.in/Sao+Caetano+do+Sul?m&lang=pt&format=";

#define DHTPIN 4
#define DHTTYPE DHT22
#define pinLedVermelho 13
#define pinLedVerde 14
#define pinBtnDesliga 15

LiquidCrystal_I2C lcd(0x27, 20, 4);
DHT sensor(DHTPIN, DHTTYPE);
Botao btnDesliga(pinBtnDesliga);

void MensagemLCDTemp_Servidores(float, float, String);
String pedirParaApiClima(String);
void MensagemLCDTemp_APIclima(int, String);

void setup()
{
  Serial.begin(115200);

  pinMode(pinLedVermelho, OUTPUT);
  pinMode(pinLedVerde, OUTPUT);

  btnDesliga.iniciar();
  sensor.begin();
  lcd.init();
  lcd.backlight();
  WiFi.begin(nomeRedeWiFi, senhaRedeWiFi);

  Serial.print("\n\rIniciando conexão WiFi. . . \n\r");
  lcd.setCursor(0, 0);
  lcd.print("Iniciando WiFi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print("#");
    delay(500);
  }

  Serial.print("\n\rConectado com sucesso!\n\r");
  lcd.setCursor(0, 0);
  lcd.print("Wifi conectado");
  Serial.printf("Endereço IPv4: %s\n\r", WiFi.localIP().toString().c_str());
  Serial.printf("Endereço MAC: %s\n\r", WiFi.macAddress().c_str());
}

void loop()
{
  btnDesliga.atualizar();
  float umidade = sensor.readHumidity();
  float temperatura = sensor.readTemperature();
  static String status = "Ok";
  const uint32_t intervaloEnvio_ms = 3000;
  static int ultimoEnvio_ms;

  int temperatura_rua;
  String umidade_rua;
  temperatura_rua = pedirParaApiClima("%t").toInt();
  umidade_rua = pedirParaApiClima("%h").toInt();
  static bool estadoLedVerde = true;
  static bool estadoLedVermelho = false;
  static bool estadoAlerta = true;

  if (isnan(umidade) || isnan(temperatura))
  {
    Serial.println("Falha ao ler do sensor DHT!");
    lcd.setCursor(0, 1);
    lcd.print("Falha ao ler sensor!");
    return;
  }
  else if (millis() - ultimoEnvio_ms > intervaloEnvio_ms)
  {
    ultimoEnvio_ms = millis();
    lcd.setCursor(0, 1);
    lcd.print("                    ");

    MensagemLCDTemp_Servidores(umidade, temperatura, status);
    MensagemLCDTemp_APIclima(temperatura_rua, umidade_rua);

    lcd.setCursor(0, 0);
    lcd.print("temperatura/umidade");
  }

  if (temperatura >= 28)
  {
    if (btnDesliga.clicou()) estadoAlerta = !estadoAlerta;
       if (estadoAlerta)
    {
      estadoLedVerde = LOW;
      estadoLedVermelho = HIGH;
      status = "HI-TP";
    }
    else
    {
      estadoLedVerde = LOW;
      estadoLedVermelho = LOW;
      status = "HI-TP";
    }
  }
  else if(temperatura > 26 && temperatura < 28)
  {
status = "Danger";
  }
  else if (temperatura < 28)
  {
    estadoLedVerde = HIGH;
    estadoLedVermelho = LOW;
    status = "OK";
  }


   

    digitalWrite(pinLedVermelho, estadoLedVermelho);
    digitalWrite(pinLedVerde, estadoLedVerde);


}

void MensagemLCDTemp_Servidores(float umidade, float temperatura, String status)
{
  lcd.setCursor(0, 1);
  lcd.printf("%.1fC/%.1f%% (%s) ", temperatura, umidade, status.c_str());
  Serial.printf("%.1fC / %.1f%% (%s) ", temperatura, umidade, status.c_str());
}

void MensagemLCDTemp_APIclima(int temperatura, String umidade)
{
  lcd.setCursor(0, 2);
  lcd.printf("%dC / %s%%", temperatura, umidade.c_str());
  Serial.printf("%dC / %s", temperatura, umidade.c_str());
}

String pedirParaApiClima(String codigo)
{
  HTTPClient http;

  http.begin(enderecoApiClima + codigo);

  int codigoHTTP = http.GET();
  String resposta = " ";

  if (codigoHTTP == 200)
  {
    resposta = http.getString();
  }
  else
  {
    Serial.printf("Deu erro, Código %d", codigoHTTP);
  }

  http.end();
  return resposta;
}