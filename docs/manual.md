# Manual de código: parámetros, variables y funcionamiento

Este documento explica **línea a línea** el sketch `firmware/matrixled-esp32/matrixled-esp32.ino`. Se recomienda leerlo con el archivo abierto al lado.

---

## 1. Modelo general del programa

El ESP32 hace **dos cosas a la vez por turnos** en un único hilo:

1. **Atiende peticiones HTTP** en el puerto 80: si hay un cliente, lee la petición, extrae los parámetros y devuelve la página.
2. **Anima la matriz**: llama a `P.displayAnimate()` en cada vuelta de `loop()`. Cuando la animación termina, cambia al mensaje nuevo si hay uno pendiente.

No hay RTOS ni interrupciones propias: es un bucle cooperativo. Por eso el servidor usa un `timeoutTime` de 2 s: si un navegador se queda a medias, el ESP32 no se bloquea eternamente.

```text
            ┌─────────────────────────────────────────────┐
            │                  loop()                     │
            │                                             │
 WiFiClient │  ¿hay cliente? ──sí──> leer petición         │
 server.    │                       getData()             │
 available()│                       enviar WebPage        │
            │                       client.stop()         │
            │                                             │
            │  P.displayAnimate() ──true──> ¿nuevo texto?  │
            │                              strcpy + reset  │
            └─────────────────────────────────────────────┘
```

---

## 2. Includes

```cpp
#include <WiFi.h>
#include <ESPmDNS.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
```

| Include | Para qué sirve |
|---|---|
| `WiFi.h` | Conectar a la red, `WiFiServer`, `WiFiClient`, IP y MAC |
| `ESPmDNS.h` | Publicar `matriz.local` en la red local |
| `MD_Parola.h` | Animaciones de texto (`displayScroll`, `displayAnimate`, `setSpeed`, `setInvert`…) |
| `MD_MAX72xx.h` | Tipos de hardware, fuente de caracteres y constantes |
| `SPI.h` | Bus SPI por hardware del ESP32 (SCK/MOSI) |

---

## 3. Configuración de hardware

```cpp
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define CLK_PIN   18
#define DATA_PIN  23
#define CS_PIN    21
```

| Símbolo | Valor | Significado |
|---|---|---|
| `HARDWARE_TYPE` | `FC16_HW` | Describe cómo están cableados los módulos 8×8. FC16 es el típico módulo chino con `DIN` a la izquierda y cadena hacia la derecha. Si cambias de modelo, cambia esto o el texto saldrá desordenado. |
| `MAX_DEVICES` | `4` | Número de MAX7219 en cascada. 4 × 8 columnas = 32 columnas. Alterar este valor cambia el ancho de la matriz lógica. |
| `CLK_PIN` | 18 | Pin de reloj **solo para el constructor SPI por software** (comentado). |
| `DATA_PIN` | 23 | Pin de datos (MOSI) **solo para SPI por software**. |
| `CS_PIN` | 21 | Pin `CS`/`LOAD`. Sí se usa en el constructor activo. |

### Constructor activo (SPI por hardware)

```cpp
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
```

Al no pasar `DATA_PIN` ni `CLK_PIN`, la librería usa los pines por defecto del controlador VSPI del ESP32:

- `SCK = GPIO 18`
- `MOSI = GPIO 23`
- `MISO = GPIO 19` (no se usa)

Por tanto, `CLK_PIN` y `DATA_PIN` son **documentación del montaje**, no una configuración efectiva mientras el constructor por software esté comentado. Para usar otros GPIO:

```cpp
// Comenta el constructor de hardware y descomenta este:
MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
```

El objeto `P` es la interfaz principal hacia la matriz. Todas las órdenes (`displayScroll`, `setInvert`, `setSpeed`, `displayAnimate`, `displayClear`…) se hacen a través de él.

---

## 4. WiFi y servidor

```cpp
#if __has_include("config.h")
  #include "config.h"
#else
  #warning "config.h no encontrado: usando placeholders. Copia config.h.example a config.h."
  #define WIFI_SSID "TU_SSID"
  #define WIFI_PASSWORD "TU_PASSWORD"
  #define MDNS_NAME "matriz"
#endif

const char* ssid     = WIFI_SSID;
const char* password = WIFI_PASSWORD;
WiFiServer server(80);
```

- `config.h`: archivo **privado y no versionado** (está en `.gitignore`). Se crea copiando `config.h.example` y define `WIFI_SSID`, `WIFI_PASSWORD` y `MDNS_NAME`. Si no existe, el bloque `#else` define placeholders para que el sketch compile sin credenciales reales; el aviso aparece al compilar.
- `ssid`/`password`: credenciales. Solo redes **2.4 GHz**.
- `server(80)`: servidor TCP en el puerto HTTP estándar. `server.begin()` lo arranca en `setup()` y `server.available()` devuelve un `WiFiClient` cuando llega un navegador.

El número 80 permite escribir la URL sin puerto (`http://matriz.local/`). Si lo cambias, tendrías que poner `http://matriz.local:8080/`.

---

## 5. Parámetros de animación

```cpp
uint8_t frameDelay = 40;
textEffect_t scrollEffect = PA_SCROLL_LEFT;
```

| Variable | Tipo | Valor | Efecto |
|---|---|---|---|
| `frameDelay` | `uint8_t` | 40 | Milisegundos entre fotogramas. Es el valor inicial del slider. **Mayor número = más lento**. |
| `scrollEffect` | `textEffect_t` | `PA_SCROLL_LEFT` | Efecto de entrada y salida. Otros valores: `PA_SCROLL_RIGHT`, `PA_SCROLL_UP`, `PA_SCROLL_DOWN`, `PA_PRINT`, `PA_SPRINT`, etc. |

Cuando el usuario pulsa un radio de dirección, `getData()` hace:

```cpp
scrollEffect = (*pStart == 'R' ? PA_SCROLL_RIGHT : PA_SCROLL_LEFT);
P.setTextEffect(scrollEffect, scrollEffect);
P.displayReset();
```

`setTextEffect(entrada, salida)` aplica el mismo efecto a la entrada y a la salida del texto, y `displayReset()` reinicia la animación para que el cambio se vea en cuanto termina el ciclo actual.

El inversor:

```cpp
P.setInvert(*pStart == '1');
```

invierte los LEDs (encendido ↔ apagado) para el modo «Inversa».

La velocidad:

```cpp
int16_t speed = atoi(pStart);
P.setSpeed(speed);
frameDelay = speed;
```

`P.setSpeed()` espera **ms por paso** (no una velocidad abstracta). De ahí que el slider vaya de 10 (rápido) a 200 (lento) y que la etiqueta del HTML diga `Rápido ... Lento`.

---

## 6. Buffers y estado compartido

```cpp
#define BUF_SIZE  512
char curMessage[BUF_SIZE];
char newMessage[BUF_SIZE];
bool newMessageAvailable = false;
```

| Elemento | Tamaño/tipo | Función |
|---|---|---|
| `BUF_SIZE` | 512 | Capacidad de cada mensaje en bytes. Un carácter español UTF-8 ocupa 2 bytes en la URL y 1 byte en Latin-1 dentro del buffer. |
| `curMessage` | `char[512]` | Texto que se está mostrando ahora mismo en la matriz. |
| `newMessage` | `char[512]` | Texto recién llegado por HTTP, pendiente de aplicar. |
| `newMessageAvailable` | `bool` | Bandera: `true` cuando `getData()` terminó de decodificar un mensaje no vacío. |

Este patrón (doble buffer + flag) evita modificar `curMessage` mientras `MD_Parola` está recorriendo el texto. En `loop()`:

```cpp
if (P.displayAnimate())          // true cuando la animación se completó
{
  if (newMessageAvailable)
  {
    strcpy(curMessage, newMessage);
    newMessageAvailable = false;
  }
  P.displayReset();
}
```

---

## 7. Tiempo y cabecera HTTP

```cpp
unsigned long currentTime = millis();
unsigned long previousTime = 0;
const long timeoutTime = 2000;
```

Se usa para cortar la lectura de una petición si el cliente se queda colgado más de 2 segundos. `currentTime` se actualiza en cada iteración dentro del `while (client.connected() && currentTime - previousTime <= timeoutTime)`.

```cpp
const char WebResponse[] =
  "HTTP/1.1 200 OK\r\n"
  "Content-Type: text/html; charset=utf-8\r\n"
  "Cache-Control: no-store\r\n"
  "Connection: close\r\n"
  "\r\n";
```

| Línea | Por qué |
|---|---|
| `HTTP/1.1 200 OK` | Todo va bien; devuelve la página. |
| `Content-Type: text/html; charset=utf-8` | Indica al navegador que los bytes son HTML en UTF-8. Sin `charset`, «Computación» puede salir mal en la propia página. |
| `Cache-Control: no-store` | Evita que el navegador guarde una versión antigua del panel. |
| `Connection: close` | Cerramos el socket justo después de responder (servidor muy simple, una petición por conexión). |
| `\r\n` final vacío | Separador obligatorio entre cabeceras y cuerpo. |

---

## 8. La página web (`WebPage`)

Está declarada como un **raw string literal** de C++:

```cpp
const char WebPage[] = R"HTML(
<!DOCTYPE html>
...
)HTML";
```

Ventajas frente a la antigua concatenación de cadenas con `"..."` y `\"`:

- No hay que escapar comillas dobles (`"`), barras ni saltos de línea.
- El CSS y el JS se leen como un archivo HTML normal.
- Se puede copiar/pegar en un `.html` para probar en el navegador.

El delimitador elegido es `HTML`; puede ser cualquier identificador siempre que la secuencia `)HTML"` no aparezca dentro del contenido.

### 8.1 Estructura HTML

| Elemento | id / name | Uso |
|---|---|---|
| `<p class="wifi">` | (ninguno) | Muestra el SSID al que está conectada la ESP32 |
| `<img class="logo">` | (ninguno) | Logo genérico de 100×100 en la esquina superior derecha |
| `<section class="preview">` | `preview`, `preview-label` | Muestra el texto mientras se escribe |
| `<input type="text">` | `id="Message"`, `name="Message"`, `maxlength="255"` | Mensaje a enviar |
| `<span id="count">` | `count` | Contador `n/255` |
| Radio `ScrollType` | values `L` / `R` | Dirección del scroll |
| Radio `Invert` | values `0` / `1` | Normal / inversa |
| `<input type="range">` | `id="Speed"`, `name="Speed"`, 10–200, valor 40 | Velocidad |
| `<button id="enviar">` | `enviar` | Dispara `SendData()` |

El formulario lleva `onsubmit="return false"` y el botón es `type="button"`, de modo que **no hay recarga de página** al enviar. La navegación la hace el `XMLHttpRequest`.

La línea del WiFi contiene el marcador `__WIFI_SSID__`. Al responder, `loop()` lo localiza con `strstr()` y envía la página en tres partes: texto anterior, SSID real (`WiFi.SSID()`, o «Sin conexión» si se perdió el enlace) y texto posterior. `htmlEscape()` convierte `&`, `<`, `>`, `"` y `'` en entidades HTML para que un SSID con caracteres especiales no rompa la página. Enviar por partes evita duplicar los ~6 KB del HTML en memoria.

El logo va dentro de `<div class="head">`, un contenedor `flex`: el texto ocupa el espacio restante y la imagen (`flex:0 0 100px`, `width/height:100px`) queda siempre a la derecha y dentro de `.card`, también en móvil. Es un logo **genérico** (una «M» de Matriz hecha con puntos LED), no el del centro. El archivo `firmware/matrixled-esp32/logo.png` mide 100×100 y `tools/make_logo.py` lo genera junto con `logo.h` (los bytes en `PROGMEM`). Si cambias la imagen, vuelve a ejecutar `python3 tools/make_logo.py` para regenerar el cabecero. `loop()` responde a `GET /logo.png` con `Content-Type: image/png` y esos bytes.

### 8.2 CSS

Todo va en `<style>` dentro de la propia cadena: no hay archivos externos que el ESP32 tenga que servir.

- `:root` define variables (`--accent`, `--accent2`, `--muted`…) para cambiar el tema en un solo sitio.
- `body` usa dos `radial-gradient` oscuros y centra la tarjeta con `flex`.
- `.card` es la tarjeta: `border-radius:22px`, `backdrop-filter:blur(12px)`, sombra.
- `.segment input` se oculta (`opacity:0;position:absolute`) y se usa `input:checked + label` para pintar la opción seleccionada con un degradado. Así los radios siguen siendo accesibles y semánticos.
- `@media(max-width:420px)` reduce el padding y el tamaño del título en móviles.

### 8.3 JavaScript

```js
function updatePreview(){
  var v = document.getElementById("Message").value;
  document.getElementById("preview").textContent = v || "Tu mensaje aparecerá aquí";
  document.getElementById("count").textContent = v.length + "/255";
}
```

`textContent` (en vez de `innerHTML`) evita inyección de HTML con el texto del usuario.

```js
var strLine = "&MSG=" + encodeURIComponent(msg) +
  "/&SD=" + document.querySelector('input[name="ScrollType"]:checked').value +
  "/&I=" + document.querySelector('input[name="Invert"]:checked').value +
  "/&SP=" + document.getElementById("Speed").value;
request.open("GET", strLine + "/&nocache=" + Math.random() * 1000000, false);
request.send(null);
```

- `encodeURIComponent(msg)` convierte los caracteres no ASCII a UTF-8 porcentual: `á` → `%C3%A1`, `ñ` → `%C3%B1`, `¡` → `%C2%A1`, espacio → `%20`. Además codifica `/` y `&`, de modo que un mensaje que contenga esos caracteres no rompa los separadores `/&`.
- `/&nocache=...` añade un número aleatorio para que el navegador no reutilice una respuesta cacheada.
- `false` en `open()` hace la petición síncrona; en una página tan pequeña simplifica el código.
- Tras enviar, el botón muestra `✓ Enviado` durante 1,6 s como confirmación visual.

---

## 9. Funciones auxiliares de red

### `err2Str(wl_status_t code)`

Traduce el estado del WiFi a texto legible para el monitor serie: `IDLE`, `NO_SSID_AVAIL`, `CONNECTED`, `CONNECT_FAILED`, `DISCONNECTED`, `??`. Se usa en el bucle de espera de conexión:

```cpp
while (WiFi.status() != WL_CONNECTED)
{
  Serial.println(err2Str(WiFi.status()));
  delay(500);
}
```

### `htoi(char c)`

Convierte un dígito hexadecimal (`0-9`, `A-F`/`a-f`) a su valor 0–15. Devuelve 0 si el carácter no es hexadecimal. Se usa para interpretar `%C3`, `%A1`, etc.

### `nextUrlByte(char *&p, char *pEnd)`

```cpp
int16_t nextUrlByte(char *&p, char *pEnd)
```

| Elemento | Significado |
|---|---|
| `char *&p` | Puntero **por referencia**: la función puede avanzarlo. Tras la llamada, `p` apunta justo después del byte leído. |
| `char *pEnd` | Límite del mensaje (donde empieza `/&SD=`). Evita leer más allá. |
| Retorno | Byte leído (0–255) o `-1` si no quedan bytes. |

Si encuentra `%` seguido de dos dígitos hexadecimales, consume los 3 caracteres y devuelve el byte. Si no, devuelve el carácter literal. Es el bloque básico del decodificador.

---

## 10. `getData()`: el corazón del parseo

Firma:

```cpp
void getData(char *szMesg, uint16_t len)
```

> `len` no se usa en la versión actual: quedó de una revisión anterior. El límite real se controla con `BUF_SIZE` y con `sizeof(szBuf)` en `loop()`.

La petición completa que llega es, por ejemplo:

```text
GET /&MSG=%C3%A1%20%C3%A9/&SD=L/&I=0/&SP=40/&nocache=123456 HTTP/1.1
```

### 10.1 Localizar el mensaje

```cpp
pStart = strstr(szMesg, "/&MSG=");
pStart += 6;            // saltar "/&MSG="
pEnd   = strstr(pStart, "/&");
```

- `pStart` queda al principio del texto codificado.
- `pEnd` encuentra el primer `/&` posterior, es decir, el inicio de `/&SD=`.
- El texto a decodificar está entre `pStart` y `pEnd`.

### 10.2 Decodificar UTF-8 a Latin-1

El bucle lee bytes con `nextUrlByte()` y arma un punto de código Unicode `cp`:

| Primer byte | Bytes que consume | Cálculo | Ejemplo |
|---|---|---|---|
| `< 0x80` | 1 | `cp = b` | `A` → 0x41 |
| `0xC0–0xDF` | 2 | `((b & 0x1F) << 6) \| (b2 & 0x3F)` | `%C3%A1` → 0xE1 (`á`) |
| `0xE0–0xEF` | 3 | `((b & 0x0F) << 12) \| ((b2 & 0x3F) << 6) \| (b3 & 0x3F)` | `€` → 0x20AC (se descarta) |
| `0xF0–0xF7` | 4 | consume 3 continuaciones y fuerza `cp = 0x100` | emoji → `?` |

Después:

```cpp
*psz++ = (cp <= 0xFF) ? (char)cp : '?';
```

Ese byte único es exactamente lo que la fuente de `MD_MAX72XX` espera. El bucle también para si `psz` llega a `newMessage + BUF_SIZE - 1`, dejando sitio para el `'\0'` final.

Ver [utf8.md](utf8.md) para el recorrido byte a byte.

### 10.3 Resto de parámetros

```cpp
pStart = strstr(szMesg, "/&SD=");   // L -> PA_SCROLL_LEFT, R -> PA_SCROLL_RIGHT
pStart = strstr(szMesg, "/&I=");    // '1' -> invertir
pStart = strstr(szMesg, "/&SP=");   // atoi() -> setSpeed() + frameDelay
```

Cada bloque imprime su valor por serie, lo que facilita depurar desde el monitor.

---

## 11. `setup()`

Orden exacto y por qué:

1. `Serial.begin(115200)` — monitor serie.
2. `P.begin()` — inicializa SPI y los MAX7219.
3. `P.displayClear()` / `P.displaySuspend(false)` — matriz limpia y animación activa.
4. `P.displayScroll(curMessage, PA_LEFT, scrollEffect, frameDelay)` — configura el efecto inicial. En este momento `curMessage` aún está vacío; se rellena más abajo.
5. `curMessage[0] = newMessage[0] = '\0'` — buffers vacíos.
6. `WiFi.begin(ssid, password)` + bucle de espera con `err2Str`.
7. **mDNS**:

   ```cpp
   if (MDNS.begin(MDNS_NAME)) {
     MDNS.addService("http", "tcp", 80);
     Serial.print("mDNS listo: http://");
     Serial.print(MDNS_NAME);
     Serial.println(".local");
   }
   ```

   `MDNS.begin()` publica el nombre definido en `config.h` (`matriz` por defecto) en el multicast de la red. `addService()` además anuncia un servicio HTTP/TCP 80, para que sistemas tipo Bonjour lo detecten como equipo web. El monitor serie imprime la URL resultante.

8. `server.begin()` — arranca el servidor.
9. `Serial.println(WiFi.macAddress())` — imprime la MAC (útil para reserva DHCP en el router).
10. Mensaje inicial:

    ```cpp
    strcpy(curMessage, "Computaci\363n y Rob\363tica");
    ```

    `\363` es una **secuencia de escape octal**: 363₈ = 243₁₀ = 0xF3 = `ó` en Latin-1. Se usa octal en vez de `\xF3` porque, tras una escape hexadecimal, C++ podría seguir consumiendo caracteres hexadecimales (`\xF3tica` → la `t` no es hex, pero en `\xE1a` la `a` sí lo sería). Con tres dígitos octales no hay ambigüedad.

    Ojo: este mensaje **no pasa por `getData()`**, por eso tiene que ir ya en Latin-1. Si escribieras `"Computación"` directamente en UTF-8, verías `ComputaciÃ³n`.

11. `Serial.println(WiFi.localIP())` — IP asignada por DHCP.

---

## 12. `loop()`

```cpp
WiFiClient client = server.available();
char szBuf[2048];
uint16_t idxBuf = 0;
```

`szBuf` guarda la petición HTTP completa. Se amplió a 2048 bytes porque una URL con 255 caracteres acentuados codificados (`%C3%A1` = 6 caracteres por letra) puede superar los 1024 bytes del original. Además:

```cpp
if (idxBuf < sizeof(szBuf) - 1) szBuf[idxBuf++] = (char)c;
```

protege contra desbordamiento aunque llegue una petición enorme. Siempre queda un byte para el `'\0'`.

Dentro del `while`, se detecta el fin de cabeceras cuando `currentLine.length() == 0` (dos saltos de línea seguidos). Entonces:

```cpp
szBuf[idxBuf] = '\0';
client.flush();
getData(szBuf, BUF_SIZE);
client.print(WebResponse);
client.print(WebPage);
client.println();
break;
```

Después `client.stop()` cierra la conexión. Finalmente se llama a `P.displayAnimate()` y se aplica el mensaje pendiente si la animación ya terminó.

---

## 13. Tabla completa de variables y constantes

| Nombre | Tipo | Valor inicial | Rol |
|---|---|---|---|
| `HARDWARE_TYPE` | macro | `MD_MAX72XX::FC16_HW` | Tipo de módulo LED |
| `MAX_DEVICES` | macro | `4` | Módulos en cascada |
| `CLK_PIN` / `DATA_PIN` / `CS_PIN` | macro | 18 / 23 / 21 | Pines (solo CS efectivo con SPI hardware) |
| `header` | `String` | `""` | Variable heredada, no se usa |
| `ssid` / `password` | `const char*` | placeholders | Credenciales WiFi |
| `server` | `WiFiServer` | puerto 80 | Servidor HTTP |
| `frameDelay` | `uint8_t` | 40 | ms/frame inicial |
| `scrollEffect` | `textEffect_t` | `PA_SCROLL_LEFT` | Efecto inicial |
| `BUF_SIZE` | macro | 512 | Tamaño de mensajes |
| `curMessage` | `char[512]` | `""` | Texto en pantalla |
| `newMessage` | `char[512]` | `""` | Texto pendiente |
| `newMessageAvailable` | `bool` | `false` | Flag de cambio |
| `currentTime` / `previousTime` | `unsigned long` | `millis()` / 0 | Control de timeout |
| `timeoutTime` | `const long` | 2000 | ms máx. leyendo petición |
| `WebResponse` | `const char[]` | cabeceras HTTP | Respuesta |
| `WebPage` | `const char[]` | HTML raw string | Página servida |
| `P` | `MD_Parola` | — | Objeto de la matriz |
| `szBuf` | `char[2048]` | — | Buffer de petición en `loop()` |
| `idxBuf` | `uint16_t` | 0 | Índice de escritura en `szBuf` |

---

## 14. Modificaciones habituales

| Quieres... | Cambia |
|---|---|
| Otro nombre mDNS | `MDNS_NAME` en `config.h` → `http://otro.local` |
| Otra contraseña WiFi | `WIFI_PASSWORD` en `config.h` |
| Más/menos módulos | `MAX_DEVICES` (y el cableado en cascada) |
| Otro modelo de matriz | `HARDWARE_TYPE` |
| Texto inicial distinto | `strcpy(curMessage, "...")` usando bytes Latin-1 (`\363`, `\341`, `\351`…) |
| Velocidad por defecto | `frameDelay` y el `value` del slider |
| Efecto por defecto | `scrollEffect` y el radio marcado en HTML |
| Colores del panel | Variables `--accent`, `--accent2`, `--bg` en el CSS |
| Límite de texto | `maxlength` del input y `BUF_SIZE` |
| IP fija | `WiFi.config(...)` antes de `WiFi.begin(...)` (ver [red.md](red.md)) |

Tras cualquier cambio: compilar, subir y abrir el monitor serie para ver los valores impresos.

---

## 15. Consumo de recursos medido

Con ESP32 core 4.0.0 y placa `esp32:esp32:esp32`:

```text
Sketch usa 1033848 bytes (78%) de flash (máx. 1310720)
Variables globales 53396 bytes (16%) de RAM (máx. 327680)
Quedan 274284 bytes para variables locales
```

El HTML embebido es de unos 6,5 KB y se almacena en flash (`const`), no en RAM.

---

## 16. Seguridad

- La contraseña WiFi se guarda en `config.h`, que está excluido por `.gitignore` y por tanto no se sube. Aun así está en claro en la flash del ESP32: para un despliegue real guarda credenciales en NVS.
- No hay autenticación en la web: cualquiera en la misma red puede cambiar el mensaje.
- mDNS solo funciona en la red local, pero eso **no** es una medida de seguridad: cualquier equipo de esa red puede resolver `matriz.local`.
- El texto viaja por GET, por lo que queda en logs del navegador y en el monitor serie. Para un despliegue serio, usa POST.

---

Volver al [README](../README.md).
