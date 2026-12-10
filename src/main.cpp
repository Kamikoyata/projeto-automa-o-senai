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

#define NOME_PORTAL "Farm_de_bitcoin_do_Tutu"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint32_t TEMPO_PORTAL_SEG = 120;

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


#define BROKER "a1vlafyp0y7lts-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-sala-servidores"
#define CERT_CA "/certs/AmazonRootCA1 (1).pem"
#define CERT_DISPOSITIVOS "/certs/dispositivo (1).crt"
#define CERT_CHAVE "/certs/private.key"
#define BASE_TOPICO "senai134/cadu"
#define FUSO_HORARIO_LOCAL "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600;
const uint32_t INTERVALO_ENVIO_MS = 5000;

const char *TOPICO_PUB[] = {
    BASE_TOPICO "/telemetria", //* indice 0  -> envia dados da telemetria
    BASE_TOPICO "/resposta"    //* indice 1  -> confirma o comando
};

const char *TOPICO_SUB[] = {
    BASE_TOPICO "/comando" //* indice 0  -> recebe o comando
};

ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

void setup()
{
  Serial.begin(115200);
  pinMode(pinLedVermelho, OUTPUT);
  pinMode(pinLedVerde, OUTPUT);

  btnDesliga.iniciar();
  sensor.begin();
  lcd.init();
  lcd.backlight();

  configurarDebug(DEBUG_INFO);

   lcd.setCursor(0, 0);
  lcd.print("Iniciando WiFi...   ");

  conectividade.registrarCallbackWiFiConectado([]() {
    Serial.print("\n\rConectado com sucesso!\n\r");
    lcd.setCursor(0, 0);
    lcd.print("Wifi conectado      ");
    Serial.printf("Endereco IPv4: %s\n\r", WiFi.localIP().toString().c_str());
    Serial.printf("Endereco MAC: %s\n\r", WiFi.macAddress().c_str());

    configTime(-3 * 3600, 0, "pool.ntp.org", "time.google.com");
  });

  ConfigAWS confAWS = {BROKER, PORTA_BROKER, CLIENT_ID, CERT_CA, CERT_DISPOSITIVOS, CERT_CHAVE};
  conectividade.beginAWS({nomeRedeWiFi, senhaRedeWiFi}, confAWS, topicos);

}

void loop()
{
  btnDesliga.atualizar();
  conectividade.update();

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

    lcd.setCursor(0, 3);
    lcd.print(conectividade.mqttConectado() ? "AWS: OK " : "AWS: OFF");

    JsonDocument doc;
    doc["dispositivo"] = CLIENT_ID;
    doc["temperatura_sala"] = temperatura;
    doc["umidade_sala"] = umidade;
    doc["temperatura_externa"] = temperatura_rua;
    doc["umidade_externa"] = umidade_rua.toInt();
    doc["status"] = status;
    doc["timestamp"] =  (long)time(nullptr);

    String payload;
    serializeJson(doc, payload);
    conectividade.publicar(0, payload);
    Serial.printf("\n\rEnviado AWS: %s\n\r", payload.c_str());
  }
  if (temperatura >= 28)
  {
    if (btnDesliga.clicou())
      estadoAlerta = !estadoAlerta;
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
  else if (temperatura > 26 && temperatura < 28)
  {
    status = "Risco";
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

