#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// Configurações da rede Wi-Fi do Wokwi
const char* nomeRede = "Wokwi-GUEST";
const char* senhaRede = "";

// Chave de gravação do ThingSpeak
const char* chaveThingSpeak = "UA_WRITE_API_KEY";

// Configurações do sensor DHT22
#define PINO_DHT 15
#define TIPO_DHT DHT22

DHT dht(PINO_DHT, TIPO_DHT);

// Intervalo de envio: 20 segundos
const unsigned long intervaloEnvio = 20000;

// Intervalo entre tentativas de reconexão: 10 segundos
const unsigned long intervaloReconexao = 10000;

unsigned long ultimoEnvio = 0;
unsigned long ultimaTentativaWiFi = 0;

// Inicia uma tentativa de conexão Wi-Fi
void conectarWiFi() {
  Serial.println("Tentando conectar ao Wi-Fi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(nomeRede, senhaRede);
}

// Verifica a conexão sem travar o programa
void verificarWiFi(unsigned long tempoAtual) {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  if (tempoAtual - ultimaTentativaWiFi >= intervaloReconexao) {
    ultimaTentativaWiFi = tempoAtual;
    conectarWiFi();
  }
}

// Realiza a leitura da temperatura
bool lerTemperatura(float& temperatura) {
  temperatura = dht.readTemperature();

  if (isnan(temperatura)) {
    Serial.println("Erro ao ler o sensor DHT22.");
    return false;
  }

  return true;
}

// Envia a temperatura para o Field 1 do ThingSpeak
void enviarParaThingSpeak(float temperatura) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Envio cancelado: Wi-Fi desconectado.");
    return;
  }

  HTTPClient http;

  String endereco = "http://api.thingspeak.com/update?api_key=";
  endereco += chaveThingSpeak;
  endereco += "&field1=";
  endereco += String(temperatura, 2);

  http.begin(endereco);

  int codigoHttp = http.GET();

  if (codigoHttp == 200) {
    String resposta = http.getString();

    if (resposta.toInt() > 0) {
      Serial.println("Temperatura enviada ao ThingSpeak.");
    } else {
      Serial.println("O ThingSpeak não gravou o valor.");
      Serial.println("Verifique a chave e aguarde o intervalo de envio.");
    }
  } else {
    Serial.print("Erro HTTP: ");
    Serial.println(codigoHttp);
  }

  http.end();
}

void setup() {
  Serial.begin(115200);

  dht.begin();
  conectarWiFi();

  Serial.println("Sistema iniciado.");
}

void loop() {
  unsigned long tempoAtual = millis();

  verificarWiFi(tempoAtual);

  if (tempoAtual - ultimoEnvio >= intervaloEnvio) {
    ultimoEnvio = tempoAtual;

    float temperatura;

    if (lerTemperatura(temperatura)) {
      Serial.print("Temperatura: ");
      Serial.print(temperatura, 2);
      Serial.println(" °C");

      enviarParaThingSpeak(temperatura);
    }
  }
}
