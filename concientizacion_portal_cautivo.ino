#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <user_interface.h>
#include <string.h>
#include <queue.h> // Provee la macro STAILQ_NEXT usada para recorrer station_info

// ================== CONFIGURACIÓN OLED ==================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ================== SERVIDORES ==================
ESP8266WebServer server(80);
DNSServer dnsServer;

// ================== CONFIGURACIÓN  ==================
const char* AP_SSID = "WiFi Gratis"; //Nombre de la red wifi
const IPAddress AP_IP(192, 168, 4, 1); //IP aisganada

// ================== ESTADÍSTICAS ==================
int conexionesUnicas = 0;      // Dispositivos distintos vistos (por MAC)
int visitasTotales = 0;        // Cada vez que alguien se une (aunque repita MAC)
const int MAX_CLIENTES = 20;
uint8_t clientesActivos[MAX_CLIENTES][6];
int totalClientesActivos = 0;
bool primerChequeo = true;
unsigned long ultimoChequeo = 0;
const unsigned long INTERVALO_CHEQUEO = 1000;

void mostrarOLED();
void manejarPaginaPrincipal();
void manejarNoDetectado();
void registrarConexionEnSerial(uint8_t *mac, bool esNueva);
String macToString(uint8_t *mac);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n--- Taller de Concientización WiFi ---");
//
  Wire.begin(4, 5);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("Error al iniciar el OLED");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("WiFi Gratis");
    display.println("Portal activo");
    display.println("Iniciando...");
    display.display();
  }

  // ---------- Crear el Access Point abierto ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID);

  // Rutas típicas de detección de portal cautivo en distintos sistemas
  server.on("/", HTTP_GET, manejarPaginaPrincipal);
  server.on("/generate_204", HTTP_GET, manejarPaginaPrincipal);        // Android
  server.on("/gen_204", HTTP_GET, manejarPaginaPrincipal);             // Android (variante)
  server.on("/hotspot-detect.html", HTTP_GET, manejarPaginaPrincipal); // iOS / macOS
  server.on("/library/test/success.html", HTTP_GET, manejarPaginaPrincipal); // iOS (variante)
  server.on("/connecttest.txt", HTTP_GET, manejarPaginaPrincipal);     // Windows
  server.on("/ncsi.txt", HTTP_GET, manejarPaginaPrincipal);            // Windows
  server.on("/redirect", HTTP_GET, manejarPaginaPrincipal);            // Windows (variante)
  server.onNotFound(manejarPaginaPrincipal);
  server.begin();

  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(53, "*", AP_IP);

  Serial.println("Access Point creado (abierto): " + String(AP_SSID));
  Serial.println("Portal cautivo activo en http://192.168.4.1/");
  Serial.println("IP del AP: " + WiFi.softAPIP().toString());
  Serial.println("MAC          | Evento");
  Serial.println("---------------------------");

  conexionesUnicas = 0;
  visitasTotales = 0;
  totalClientesActivos = 0;
  primerChequeo = true;
  memset(clientesActivos, 0, sizeof(clientesActivos));
  mostrarOLED();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  if (millis() - ultimoChequeo < INTERVALO_CHEQUEO) {
    return;
  }
  ultimoChequeo = millis();

  struct station_info *station = wifi_softap_get_station_info();
  uint8_t clientesActuales[MAX_CLIENTES][6];
  int totalActuales = 0;
  struct station_info *actual = station;

  while (actual != nullptr && totalActuales < MAX_CLIENTES) {
    memcpy(clientesActuales[totalActuales], actual->bssid, 6);
    totalActuales++;
    actual = STAILQ_NEXT(actual, next);
  }

  if (station != nullptr) {
    wifi_softap_free_station_info();
  }

  if (primerChequeo) {
    primerChequeo = false;
    memcpy(clientesActivos, clientesActuales, sizeof(clientesActuales));
    totalClientesActivos = totalActuales;
    conexionesUnicas = totalActuales;
    visitasTotales = totalActuales;
    for (int i = 0; i < totalActuales; i++) {
      registrarConexionEnSerial(clientesActuales[i], true);
    }
    mostrarOLED();
    return;
  }

  for (int i = 0; i < totalActuales; i++) {
    bool yaEstaba = false;
    for (int j = 0; j < totalClientesActivos; j++) {
      if (memcmp(clientesActuales[i], clientesActivos[j], 6) == 0) {
        yaEstaba = true;
        break;
      }
    }

    if (!yaEstaba) {
      conexionesUnicas++;
      visitasTotales++;
      registrarConexionEnSerial(clientesActuales[i], true);
    }
  }

  memcpy(clientesActivos, clientesActuales, sizeof(clientesActuales));
  totalClientesActivos = totalActuales;
  mostrarOLED();
}

// Convierte una MAC a texto legible, ej: "AA:BB:CC:DD:EE:FF"
String macToString(uint8_t *mac) {
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

void registrarConexionEnSerial(uint8_t *mac, bool esNueva) {
  Serial.print(macToString(mac));
  Serial.print(" | ");
  Serial.print("t=");
  Serial.print(millis() / 1000);
  Serial.println("s -> nueva conexión");
}

void mostrarOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("WiFi Educativo");
  display.println("---------------------");
  display.print("Unicos: ");
  display.println(String(conexionesUnicas));
  display.println("");
  display.print("Ahora: ");
  display.println(String(WiFi.softAPgetStationNum()));
  display.println("");
  display.println("++++++++++++++++++++");
  display.display();
}
//Pagina web que se visualiza al conectar con el AP //
void manejarPaginaPrincipal() {
  String html = "<!DOCTYPE html>";
  html += "<html>";
  html += "<head>";
  html += "<meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<title>Concientización WiFi</title>";
  html += "<style>body{font-family:Arial;background:#111827;color:#fff;text-align:center;padding:30px}.card{max-width:700px;margin:auto;background:#1f2937;padding:25px;border-radius:12px}h1{color:#fbbf24}button{padding:12px 20px;border:0;border-radius:8px;background:#2563eb;color:#fff}</style>";
  html += "</head>";
  html += "<body>";
  html += "<div class='card'>";
  html += "<h1>⚠ Red WiFi Pública</h1>";
  html += "<p>Conectarse a redes WiFi abiertas puede permitir que terceros intercepten contraseñas, mensajes y datos personales.</p>";
  html += "<p>Este no es el caso ya que es un mensaje de concientización para que tengas cuidado</p>";
  html += "<p>Un mensaje de tu amigo : ROCURUN</p>";
  html += "<p>Sigueme en nuestras redes:</p>";
  html += "<p><b>Instagram - Twitter @rocurun</b></p>";
  html += "</div>";
  html += "</body>";
  html += "</html>";

  server.send(200, "text/html; charset=utf-8", html);
}