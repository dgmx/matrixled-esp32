#include <WiFi.h>
#include <ESPmDNS.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <string.h>
#include "logo.h"

// Configuracion privada: config.h NO se versiona. Copia config.h.example y rellenalo.
// Si no existe, se usan placeholders para que el sketch compile igualmente.
#if __has_include("config.h")
  #include "config.h"
#else
  #warning "config.h no encontrado: usando placeholders. Copia config.h.example a config.h."
  #define WIFI_SSID "TU_SSID"
  #define WIFI_PASSWORD "TU_PASSWORD"
  #define MDNS_NAME "matriz"
#endif

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define CLK_PIN   18 // or SCK
#define DATA_PIN  23 // or MOSI
#define CS_PIN    21 // or SS

// HARDWARE SPI
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
// SOFTWARE SPI
//MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

// Variable to store the HTTP request
String header;

// WiFi login parameters - network name and password
// const char* ssid = "Nombr3-Wifi";
// const char* password = "P4ssw0rd";

const char* ssid     = WIFI_SSID;     // Definido en config.h (no versionado)
const char* password = WIFI_PASSWORD; // Definido en config.h (no versionado)

// WiFi Server object and parameters
WiFiServer server(80);

// Scrolling parameters
uint8_t frameDelay = 40;  // default frame delay value
textEffect_t	scrollEffect = PA_SCROLL_LEFT;

// Global message buffers shared by Wifi and Scrolling functions
#define BUF_SIZE  512
char curMessage[BUF_SIZE];
char newMessage[BUF_SIZE];
bool newMessageAvailable = false;

// Current time
unsigned long currentTime = millis();
// Previous time
unsigned long previousTime = 0; 
// Define timeout time in milliseconds (example: 2000ms = 2s)
const long timeoutTime = 2000;

const char WebResponse[] = "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n";

const char WebPage[] = R"HTML(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 MatrixLED · Panel de control</title>
<style>
:root{
  --bg:#0b1020; --line:#26304d; --txt:#e8edff; --muted:#93a0c4;
  --accent:#5b8cff; --accent2:#9d6bff;
}
*{box-sizing:border-box}
body{
  margin:0; min-height:100vh; display:flex; align-items:center; justify-content:center;
  padding:24px 16px; color:var(--txt);
  font-family:system-ui,-apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
  background:radial-gradient(circle at 15% 10%,#1d2b5c 0,transparent 45%),
             radial-gradient(circle at 85% 90%,#3a1d5c 0,transparent 45%),var(--bg);
}
.card{
  width:min(100%,520px); padding:28px; border-radius:22px;
  background:linear-gradient(160deg,rgba(255,255,255,.07),rgba(255,255,255,.02));
  border:1px solid rgba(255,255,255,.10);
  box-shadow:0 20px 60px rgba(0,0,0,.45);
  backdrop-filter:blur(12px);
}
.head{display:flex;align-items:flex-start;gap:14px;margin-bottom:22px}
.head-text{flex:1;min-width:0}
.logo{flex:0 0 100px;width:100px;height:100px;object-fit:contain;
  border-radius:12px;border:1px solid var(--line);background:#0d1326}
.badge{display:inline-flex;align-items:center;gap:8px;padding:6px 12px;border-radius:999px;
  background:rgba(91,140,255,.15);border:1px solid rgba(91,140,255,.35);
  color:#bcd0ff;font-size:11px;letter-spacing:.09em;text-transform:uppercase}
.dot{width:8px;height:8px;border-radius:50%;background:#4ade80;box-shadow:0 0 12px #4ade80}
h1{margin:16px 0 4px;font-size:26px;line-height:1.2}
.sub{margin:0 0 8px;color:var(--muted);font-size:14px}
.wifi{margin:0;color:var(--muted);font-size:12px;word-break:break-word}
.wifi strong{color:#7dffd0;font-weight:600}
.preview{
  margin:0 0 22px;padding:16px;border-radius:14px;background:#070b18;
  border:1px solid var(--line);font-family:ui-monospace,Menlo,Consolas,monospace;
  font-size:15px;color:#7dffd0;text-shadow:0 0 12px rgba(125,255,208,.45);
  white-space:pre-wrap;word-break:break-word;min-height:54px;
}
.preview-label{display:block;margin-bottom:8px;color:var(--muted);
  font-size:11px;letter-spacing:.1em;text-transform:uppercase}
.field{display:block;margin:0 0 8px;font-size:13px;color:var(--muted)}
.row{margin-bottom:18px}
input[type=text]{
  width:100%;padding:13px 14px;border-radius:12px;border:1px solid var(--line);
  background:#0d1326;color:var(--txt);font-size:15px;outline:none;transition:.2s;
}
input[type=text]:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(91,140,255,.18)}
.hint{display:flex;justify-content:space-between;margin-top:6px;color:var(--muted);font-size:11px}
.segment{display:flex;gap:8px;flex-wrap:wrap}
.segment input{position:absolute;opacity:0;pointer-events:none}
.segment label{
  flex:1 1 120px;text-align:center;padding:10px 12px;border-radius:11px;cursor:pointer;
  border:1px solid var(--line);background:#0d1326;color:var(--muted);font-size:13px;transition:.2s;
}
.segment input:checked + label{
  color:#fff;border-color:transparent;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  box-shadow:0 8px 20px rgba(91,140,255,.25);
}
.slider{display:flex;align-items:center;gap:10px;font-size:12px;color:var(--muted)}
input[type=range]{flex:1;accent-color:var(--accent)}
.val{min-width:38px;text-align:right;color:var(--txt);font-variant-numeric:tabular-nums}
button{
  width:100%;margin-top:6px;padding:15px;border:0;border-radius:14px;cursor:pointer;
  font-size:15px;font-weight:650;color:#fff;
  background:linear-gradient(135deg,var(--accent),var(--accent2));
  box-shadow:0 10px 25px rgba(91,140,255,.3);transition:transform .15s,filter .15s;
}
button:hover{filter:brightness(1.08)}
button:active{transform:translateY(1px)}
footer{margin-top:18px;text-align:center;color:var(--muted);font-size:11px}
@media(max-width:420px){.card{padding:20px}h1{font-size:22px}}
</style>
</head>
<body>
<main class="card">
  <div class="head">
    <div class="head-text">
      <span class="badge"><span class="dot"></span>ESP32 · Matriz LED</span>
      <h1>IES Campos de Nijar</h1>
      <p class="sub">Computación y Robótica · Departamento de Informática</p>
      <p class="wifi">WiFi conectada: <strong>__WIFI_SSID__</strong></p>
    </div>
    <img class="logo" src="/logo.png" alt="Logo" width="100" height="100">
  </div>

  <section class="preview">
    <span class="preview-label">Vista previa</span>
    <span id="preview">Tu mensaje aparecerá aquí</span>
  </section>

  <form id="data_form" onsubmit="return false">
    <div class="row">
      <label class="field" for="Message">Mensaje</label>
      <input id="Message" type="text" name="Message" maxlength="255" autocomplete="off"
             placeholder="Escribe con acentos: á é í ó ú ñ" oninput="updatePreview()">
      <div class="hint"><span>Se mostrará en la matriz</span><span id="count">0/255</span></div>
    </div>

    <div class="row">
      <span class="field">Dirección del scroll</span>
      <div class="segment">
        <input id="sdL" type="radio" name="ScrollType" value="L" checked>
        <label for="sdL">← Izquierda</label>
        <input id="sdR" type="radio" name="ScrollType" value="R">
        <label for="sdR">Derecha →</label>
      </div>
    </div>

    <div class="row">
      <span class="field">Modo</span>
      <div class="segment">
        <input id="inv0" type="radio" name="Invert" value="0" checked>
        <label for="inv0">Normal</label>
        <input id="inv1" type="radio" name="Invert" value="1">
        <label for="inv1">Inversa</label>
      </div>
    </div>

    <div class="row">
      <label class="field" for="Speed">Velocidad</label>
      <div class="slider">
        <span>Rápido</span>
        <input id="Speed" name="Speed" type="range" min="10" max="200" value="40" oninput="updateSpeed()">
        <span>Lento</span>
        <span class="val" id="speedVal">40</span>
      </div>
    </div>

    <button id="enviar" type="button" onclick="SendData()">Enviar a la matriz</button>
  </form>
  <footer>Control remoto ESP32 · Diego J. González 2026</footer>
</main>

<script>
function updatePreview(){
  var v = document.getElementById("Message").value;
  document.getElementById("preview").textContent = v || "Tu mensaje aparecerá aquí";
  document.getElementById("count").textContent = v.length + "/255";
}
function updateSpeed(){
  document.getElementById("speedVal").textContent = document.getElementById("Speed").value;
}
function SendData(){
  var msg = document.getElementById("Message").value;
  var strLine = "&MSG=" + encodeURIComponent(msg) +
    "/&SD=" + document.querySelector('input[name="ScrollType"]:checked').value +
    "/&I=" + document.querySelector('input[name="Invert"]:checked').value +
    "/&SP=" + document.getElementById("Speed").value;
  var request = new XMLHttpRequest();
  request.open("GET", strLine + "/&nocache=" + Math.random() * 1000000, false);
  request.send(null);
  var btn = document.getElementById("enviar");
  btn.textContent = "✓ Enviado";
  setTimeout(function(){ btn.textContent = "Enviar a la matriz"; }, 1600);
}
</script>
</body>
</html>
)HTML";

const char *err2Str(wl_status_t code)
{
  switch (code)
  {
  case WL_IDLE_STATUS:    return("IDLE");           break; // WiFi is in process of changing between statuses
  case WL_NO_SSID_AVAIL:  return("NO_SSID_AVAIL");  break; // case configured SSID cannot be reached
  case WL_CONNECTED:      return("CONNECTED");      break; // successful connection is established
  case WL_CONNECT_FAILED: return("CONNECT_FAILED"); break; // password is incorrect
  case WL_DISCONNECTED:   return("CONNECT_FAILED"); break; // module is not configured in station mode
  default: return("??");
  }
}

// Escapa caracteres especiales para insertar el SSID de forma segura en el HTML.
String htmlEscape(const String &s)
{
  String out;
  out.reserve(s.length() + 8);
  for (unsigned int i = 0; i < s.length(); i++)
  {
    char c = s.charAt(i);
    switch (c)
    {
    case '&':  out += "&amp;";  break;
    case '<':  out += "&lt;";   break;
    case '>':  out += "&gt;";   break;
    case '"':  out += "&quot;"; break;
    case '\'': out += "&#39;";  break;
    default:   out += c;
    }
  }
  return out;
}

uint8_t htoi(char c)
{
  c = toupper(c);
  if ((c >= '0') && (c <= '9')) return(c - '0');
  if ((c >= 'A') && (c <= 'F')) return(c - 'A' + 0xa);
  return(0);
}

// Devuelve el siguiente byte de la URL (%XX o carácter literal) y avanza el puntero.
// -1 si no quedan bytes.
int16_t nextUrlByte(char *&p, char *pEnd)
{
  if (p >= pEnd) return -1;

  if ((*p == '%') && (p + 2 < pEnd) && isxdigit((uint8_t)p[1]) && isxdigit((uint8_t)p[2]))
  {
    uint8_t v = (htoi(p[1]) << 4) | htoi(p[2]);
    p += 3;
    return v;
  }

  return (uint8_t)*p++;
}

void getData(char *szMesg, uint16_t len)
// Message may contain data for:
// New text (/&MSG=)
// Scroll direction (/&SD=)
// Invert (/&I=)
// Speed (/&SP=)
{
  char *pStart, *pEnd;      // pointer to start and end of text

  // check text message
  pStart = strstr(szMesg, "/&MSG=");
  Serial.println("pStart: ");
  Serial.println(pStart);
  if (pStart != NULL)
  {
    char *psz = newMessage;

    pStart += 6;  // skip to start of data
    pEnd = strstr(pStart, "/&");

    if (pEnd != NULL)
    {
      while ((pStart < pEnd) && (psz < newMessage + BUF_SIZE - 1))
      {
        int16_t b = nextUrlByte(pStart, pEnd);
        if (b < 0) break;

        uint32_t cp;  // punto de código Unicode

        if (b < 0x80)                    // ASCII (1 byte)
        {
          cp = b;
        }
        else if ((b & 0xE0) == 0xC0)     // UTF-8 de 2 bytes
        {
          int16_t b2 = nextUrlByte(pStart, pEnd);
          if (b2 < 0) break;
          cp = ((b & 0x1F) << 6) | (b2 & 0x3F);
        }
        else if ((b & 0xF0) == 0xE0)     // UTF-8 de 3 bytes
        {
          int16_t b2 = nextUrlByte(pStart, pEnd);
          int16_t b3 = nextUrlByte(pStart, pEnd);
          if ((b2 < 0) || (b3 < 0)) break;
          cp = ((b & 0x0F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
        }
        else if ((b & 0xF8) == 0xF0)     // UTF-8 de 4 bytes (emojis, etc.)
        {
          nextUrlByte(pStart, pEnd);
          nextUrlByte(pStart, pEnd);
          nextUrlByte(pStart, pEnd);
          cp = 0x100;                    // no existe en la fuente -> '?'
        }
        else
        {
          cp = b;                        // Latin-1 directo (compatibilidad)
        }

        // La fuente de MD_MAX72xx usa Latin-1: á=E1, é=E9, í=ED, ó=F3, ú=FA, ñ=F1...
        *psz++ = (cp <= 0xFF) ? (char)cp : '?';
      }

      *psz = '\0'; // terminate the string
      newMessageAvailable = (strlen(newMessage) != 0);
      Serial.println("New Msg: ");
      Serial.println(newMessage);
    }
  }

// check scroll direction
  pStart = strstr(szMesg, "/&SD=");
  if (pStart != NULL)
  {
    pStart += 5;  // skip to start of data

    Serial.println("Scroll direction: ");
    Serial.println(*pStart);
    scrollEffect = (*pStart == 'R' ? PA_SCROLL_RIGHT : PA_SCROLL_LEFT);
    P.setTextEffect(scrollEffect, scrollEffect);
    P.displayReset();
  }

  // check invert
  pStart = strstr(szMesg, "/&I=");
  if (pStart != NULL)
  {
    pStart += 4;  // skip to start of data

    Serial.println("Invert mode: ");
    Serial.println(*pStart);
    P.setInvert(*pStart == '1');
  }

  // check speed
  pStart = strstr(szMesg, "/&SP=");
  if (pStart != NULL)
  {
    pStart += 5;  // skip to start of data

    int16_t speed = atoi(pStart);
    Serial.println("Speed: ");
    Serial.println(P.getSpeed());
    P.setSpeed(speed);
    frameDelay = speed;
  }
}

void setup() {
  Serial.begin(115200);
  
  P.begin();
  P.displayClear();
  P.displaySuspend(false);

  P.displayScroll(curMessage, PA_LEFT, scrollEffect, frameDelay);

  curMessage[0] = newMessage[0] = '\0';

  // Connect to and initialise WiFi network
  Serial.println("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.println(err2Str(WiFi.status()));
    delay(500);
  }
  Serial.println("\nWiFi connected");

  // mDNS: permite abrir la web con http://<MDNS_NAME>.local aunque cambie la IP
  if (MDNS.begin(MDNS_NAME))
  {
    MDNS.addService("http", "tcp", 80);
    Serial.print("mDNS listo: http://");
    Serial.print(MDNS_NAME);
    Serial.println(".local");
  }
  else
  {
    Serial.println("Error al iniciar mDNS");
  }

  // Start the server
  server.begin();
  Serial.println("Server started");
  Serial.println(WiFi.macAddress());

  // Set up first message as the IP address
  //sprintf(curMessage, "%03d:%03d:%03d:%03d", WiFi.localIP()[0], WiFi.localIP()[1], WiFi.localIP()[2], WiFi.localIP()[3]);
  strcpy(curMessage, "Computaci\363n y Rob\363tica");  // \363 = ó en Latin-1 (fuente de la matriz)
  Serial.println("Assigned IP ");
  Serial.println( WiFi.localIP());

}

void loop() {
  WiFiClient client = server.available();   // Listen for incoming clients
  char szBuf[2048];
  uint16_t idxBuf = 0;

  if (client) {                             // If a new client connects,
    currentTime = millis();
    previousTime = currentTime;
    Serial.println("New Client.");          // print a message out in the serial port
    String currentLine = "";                // make a String to hold incoming data from the client
    while (client.connected() && currentTime - previousTime <= timeoutTime) {  // loop while the client's connected
      currentTime = millis();
      if (client.available()) {             // if there's bytes to read from the client,
        char c = client.read();             // read a byte, then
        Serial.write(c);                    // print it out the serial monitor
        if (idxBuf < sizeof(szBuf) - 1) szBuf[idxBuf++] = (char)c;
        if (c == '\n') {                    // if the byte is a newline character
          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            szBuf[idxBuf] = '\0';
            client.flush();

            // Logo 100x100 embebido en la flash (generado desde logo.png).
            if (strncmp(szBuf, "GET /logo.png ", 14) == 0)
            {
              client.print(F("HTTP/1.1 200 OK\r\nContent-Type: image/png\r\nContent-Length: "));
              client.print(LOGO_PNG_LEN);
              client.print(F("\r\nCache-Control: public, max-age=86400\r\nConnection: close\r\n\r\n"));
              client.write(LOGO_PNG, LOGO_PNG_LEN);
              break;
            }

            getData(szBuf, BUF_SIZE);

            client.print(WebResponse);

            // Sustituye el marcador por el SSID real al que está conectada la ESP32.
            static const char SSID_MARKER[] = "__WIFI_SSID__";
            const char *marker = strstr(WebPage, SSID_MARKER);
            if (marker == nullptr)
            {
              client.print(WebPage);
            }
            else
            {
              client.write(WebPage, marker - WebPage);
              String ssidActual = (WiFi.status() == WL_CONNECTED) ? WiFi.SSID() : String("Sin conexión");
              client.print(htmlEscape(ssidActual));
              client.print(marker + strlen(SSID_MARKER));
            }
            
            // The HTTP response ends with another blank line
            client.println();
            // Break out of the while loop
            break;
          } else { // if you got a newline, then clear currentLine
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }
      }
    }
    // Clear the header variable
    header = "";
    // Close the connection
    client.stop();
    Serial.println("Client disconnected.");
    Serial.println("");
  }
  if (P.displayAnimate())
  {
    if (newMessageAvailable)
    {
      strcpy(curMessage, newMessage);
      newMessageAvailable = false;
    }
    P.displayReset();
  }
}
