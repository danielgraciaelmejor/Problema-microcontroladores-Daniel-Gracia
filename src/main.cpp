/* Ejercicio entregable 100
 * NOMBRE: DANIEL GRACIA BARRIERAS
 * DNI: 73428630A
 */

#include <Stepper.h>
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <PubSubClient.h>


Stepper myStepper(200, 14, 27, 26, 25);


const int encAPin = 23; 
const int encBPin = 22; 
const int encCPin = 16; 
const int encDPin = 15; 


const int tempPin = 4;  
OneWire oneWire(tempPin);
DallasTemperature sensors(&oneWire);


const char* ssid = "Wokwi-GUEST"; 
const char* password = "";
const char* mqtt_server = "broker.emqx.io";

WiFiClient espClient;
PubSubClient client(espClient);

const char* topic_temp = "sja003/invernadero/630/temperatura";
const char* topic_hist = "sja003/invernadero/630/historico";


int posActualMotor = 0;   
long lastMsg = 0;         
long lastHistoryUpdate = 0; 


float historico[5] = {0.0, 0.0, 0.0, 0.0, 0.0}; 

void setup_wifi();
void reconnect();

void setup() {
  Serial.begin(115200);
  
  myStepper.setSpeed(60); 
  
  pinMode(encAPin, INPUT);
  pinMode(encBPin, INPUT);
  pinMode(encCPin, INPUT);
  pinMode(encDPin, INPUT);
  
  sensors.begin();
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  
  sensors.requestTemperatures(); 
  float tempC = sensors.getTempCByIndex(0);

  // Validar rango del sensor (0 a 50 grados)
  if(tempC < 0) tempC = 0;
  if(tempC > 50) tempC = 50;

  
  // Rango Temp: 0 a 50 ºC
  // Rango Motor: 0 a 90 grados
  // El motor tiene 200 pasos/vuelta (360º)
  // 90º equivalen a: (200 / 360) * 90 = 50 pasos
  
  int posDeseada = map((int)tempC, 0, 50, 0, 50); // Mapeamos Temperatura (0-50) a Pasos (0-50)
  
  int pasosAMover = posDeseada - posActualMotor;
  if (pasosAMover != 0) {
    myStepper.step(pasosAMover);
    posActualMotor = posDeseada;
    
    Serial.print("Temp: "); Serial.print(tempC);
    Serial.print("C -> Motor Pos: "); Serial.println(posActualMotor);
  }

  int a = digitalRead(encAPin);
  int b = digitalRead(encBPin);
  int c = digitalRead(encCPin);
  int d = digitalRead(encDPin);
    
  long now = millis();
  if (now - lastMsg > 2000) {
    lastMsg = now;
    
    char tempString[8];
    dtostrf(tempC, 1, 2, tempString);
    client.publish(topic_temp, tempString);
    Serial.print("MQTT Publicado Temp: "); Serial.println(tempString);
  }

  if (now - lastHistoryUpdate > 10000) { 
    lastHistoryUpdate = now;
    
    for (int i = 0; i < 4; i++) {
      historico[i] = historico[i+1];
    }
    
    historico[4] = tempC;

    String json = "[";
    for (int i = 0; i < 5; i++) {
      json += String(historico[i]);
      if (i < 4) json += ", ";
    }
    json += "]";
 
    client.publish(topic_hist, json.c_str());
    Serial.print("MQTT Publicado Historico: "); Serial.println(json);
  }
}

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando a ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA); 
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi conectado");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  
  while (!client.connected()) {
    Serial.print("Intentando conexión MQTT...");
    
    String clientId = "ESP32Client-";
    clientId += String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("conectado");
    } else {
      Serial.print("falló, rc=");
      Serial.print(client.state());
      Serial.println(" intentando en 5 segundos");
      delay(5000);
    }
  }
}



