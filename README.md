# MatrixLED ESP32

Panel de control web para una matriz de LEDs 8×32 (4 módulos 8×8 con MAX7219) conectada a un ESP32. Permite escribir un mensaje desde el móvil u ordenador, elegir dirección de desplazamiento, modo normal/inverso y velocidad. Incluye soporte completo de acentos españoles y acceso por `mDNS` (`http://matriz.local`), además de la IP clásica.

>Estado: probado en hardware real con ESP32 DevKit V1 + 4 módulos FC16. Server HTTP 200, resolución mDNS verificada y mensaje `á é í ó ú ñ` recibido y decodificado correctamente.

---

## Qué hace

- Sirve una **landing page moderna** (HTML + CSS + JS embebidos, sin archivos externos) desde el propio ESP32.
- Envía el texto a la matriz con **UTF-8 de extremo a extremo** y lo convierte a Latin-1, que es la codificación que entiende la fuente de `MD_MAX72XX`.
- Muestra **á, é, í, ó, ú, ñ, Á, É, Í, Ó, Ú, Ñ, ¿, ¡, ü** correctamente en los LEDs (en vez del típico `Ã¡`).
- Efecto de scroll a izquierda o derecha, invertido o normal, y velocidad ajustable.
- Vista previa en vivo, contador de caracteres y confirmación visual del envío.
- Muestra el **SSID conectado** y un logo genérico de 100×100 en la esquina superior derecha.
- Acceso por IP (`http://192.168.1.138/`) o por nombre (`http://matriz.local/`).

---

## Documentación

| Documento | Contenido |
|---|---|
| [Materiales](docs/materiales.md) | BOM, fuente de alimentación, nivel lógico 3.3↔5 V, herramientas |
| [Esquema de pines](docs/pinout.md) | Tabla de GPIO, diagrama ASCII, cableado módulo a módulo, SVG |
| [Manual de código y parámetros](docs/manual.md) | Explicación profunda de cada variable, función, cabecera HTTP y bucle |
| [UTF-8 y la fuente de la matriz](docs/utf8.md) | Por qué salían caracteres raros y cómo se resolvió, byte a byte |
| [Red, mDNS e IP fija](docs/red.md) | DHCP, mDNS, reserva por MAC, IP estática, puertos |
| [Solución de problemas](docs/troubleshooting.md) | Síntomas, causas y soluciones |
| [Ejemplo sin WiFi](examples/matriz8x32_esp32_no_http/README.md) | Sketch mínimo para probar la matriz antes de añadir red |

---

## Estructura del repositorio

```text
matrixled-esp32/
├── README.md
├── LICENSE                          # MIT
├── .gitignore
├── .github/
│   └── workflows/
│       └── build.yml                # Compila en cada push / PR
├── firmware/
│   └── matrixled-esp32/
│       ├── matrixled-esp32.ino      # Sketch principal (web, mDNS, UTF-8)
│       ├── config.h.example         # Plantilla de credenciales (copiar a config.h)
│       ├── logo.png                 # Logo genérico 100x100 servido en /logo.png
│       └── logo.h                   # Bytes del logo en PROGMEM (generado)
├── tools/
│   └── make_logo.py                 # Regenera logo.png y logo.h
├── examples/
│   └── matriz8x32_esp32_no_http/
│       ├── README.md
│       └── matriz8x32_esp32_no_http.ino
└── docs/
    ├── materiales.md
    ├── pinout.md
    ├── pinout.svg
    ├── manual.md
    ├── utf8.md
    ├── red.md
    └── troubleshooting.md
```

---

## Materiales (resumen)

- 1 × ESP32 DevKit V1 (WiFi 2.4 GHz).
- 4 × módulos LED 8×8 con MAX7219, cableado tipo **FC16**.
- 1 × fuente 5 V / ≥ 2 A para la matriz + cable USB para el ESP32.
- Jumpers y breadboard; **recomendable** convertidor de nivel 3.3 V → 5 V.
- PC con Arduino IDE 2.x o `arduino-cli`.
- Red WiFi de 2.4 GHz.

Detalles y cantidades en [docs/materiales.md](docs/materiales.md).

### Caja impresa en 3D

Para alojar los 4 módulos LED en línea existe este modelo en Thingiverse:

- [thing:4655690 — caja para la matriz de 4 LEDs 8×8](https://www.thingiverse.com/thing:4655690)

Comprueba las medidas de tu módulo FC16 antes de imprimir; si no tienes impresora, una caja de cartón con las mismas dimensiones sirve para las pruebas.

---

## Pines (resumen)

| ESP32 | Destino | Observación |
|---|---|---|
| GPIO 18 | `CLK` de todos los módulos | SCK de Hardware SPI (por defecto) |
| GPIO 23 | `DIN` del módulo 1 | MOSI de Hardware SPI (por defecto) |
| GPIO 21 | `CS` / `LOAD` de todos | Se elige a mano en el constructor |
| 5 V | `VCC` de los módulos | Fuente externa, **no** del pin 5V del ESP32 para 4 módulos |
| GND | `GND` de los módulos | **Masa común obligatoria** con el ESP32 |
| GPIO 19 (MISO) | — | No se usa; el MAX7219 no envía datos al ESP32 |

Importante: el sketch define `CLK_PIN` y `DATA_PIN`, pero **se usan solo en el constructor de SPI por software, que está comentado**. Con el constructor por hardware activo, los pines son los fijos del VSPI del ESP32 (18 y 23). Ver [docs/pinout.md](docs/pinout.md) y [docs/manual.md](docs/manual.md).

---

## Puesta en marcha

### 1. Software

Instalar Arduino IDE 2.x (o `arduino-cli`) y estos paquetes:

| Paquete | Versión probada |
|---|---|
| ESP32 by Espressif Systems | 4.0.0 |
| MD_MAX72XX | 3.5.1 |
| MD_Parola | 3.7.5 |

Con `arduino-cli`:

```bash
arduino-cli core install esp32:esp32@4.0.0
arduino-cli lib install MD_MAX72XX@3.5.1
arduino-cli lib install MD_Parola@3.7.5
```

### 2. Configurar el WiFi (y el nombre mDNS)

Copiar la plantilla y rellenar los tres valores:

```bash
cp firmware/matrixled-esp32/config.h.example firmware/matrixled-esp32/config.h
```

```cpp
#define WIFI_SSID     "TU_SSID"
#define WIFI_PASSWORD "TU_PASSWORD"
#define MDNS_NAME     "matriz"     // -> http://matriz.local
```

`config.h` está en `.gitignore`, así que tus credenciales **nunca se suben al repositorio**. Si no lo creas, el sketch compila igualmente con placeholders y avisa por consola; pero no conectará a tu red. El ESP32 solo soporta WiFi **2.4 GHz**.

### 3. Cablear y alimentar

Seguir [docs/pinout.md](docs/pinout.md). Alimentar los 4 módulos con 5 V externos y unir todas las masas.

### 4. Compilar y subir

Desde el IDE: seleccionar placa **ESP32 Dev Module**, puerto USB y subir.

Con `arduino-cli`:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/matrixled-esp32
arduino-cli upload  -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32 firmware/matrixled-esp32
```

Si el puerto está ocupado por el monitor serie del IDE, ciérralo antes de subir.

### 5. Verificar

Abrir el monitor serie a 115200 baudios. Debe aparecer algo como:

```text
Connecting to
TU_SSID
WiFi connected
mDNS listo: http://matriz.local
Server started
08:3A:F2:7C:07:D8
Assigned IP
192.168.1.138
```

Desde un navegador en la misma red:

- `http://matriz.local/`
- o `http://192.168.1.138/` (sustituye por tu IP)

Escribe, por ejemplo, `Computación y Robótica en Español ¡ñ!` y pulsa **Enviar a la matriz**.

---

## Parámetros que se suelen cambiar

| Qué | Dónde | Valor por defecto |
|---|---|---|
| WiFi | `config.h` → `WIFI_SSID`, `WIFI_PASSWORD` | Placeholders |
| Nombre mDNS | `config.h` → `MDNS_NAME` | `matriz` → `matriz.local` |
| Nº de módulos | `MAX_DEVICES` | `4` (8×32) |
| Tipo de hardware | `HARDWARE_TYPE` | `MD_MAX72XX::FC16_HW` |
| CS | `CS_PIN` | `21` |
| Velocidad inicial | `frameDelay` | `40` ms (mayor = más lento) |
| Efecto inicial | `scrollEffect` | `PA_SCROLL_LEFT` |
| Mensaje inicial | `strcpy(curMessage, ...)` | `Computación y Robótica` |
| Texto máximo | `maxlength` del input + `BUF_SIZE` | 255 caracteres / 512 bytes |
| Timeout HTTP | `timeoutTime` | 2000 ms |

La explicación completa de todas las variables está en [docs/manual.md](docs/manual.md).

---

## Pruebas realizadas

| Prueba | Resultado |
|---|---|
| Compilación ESP32 core 4.0.0 | OK — 78% flash, 16% RAM |
| Subida serie `/dev/ttyUSB0` | OK, verificado por esptool |
| `GET /` por IP | HTTP 200, 6588 bytes |
| `GET /` por `matriz.local` | HTTP 200, resuelve a `192.168.1.138` |
| Petición del formulario con acentos | `New Msg: á é í ó ú ñ` correcto en el monitor serie |

---

## Limitaciones

- La fuente de `MD_MAX72XX` cubre Latin-1. Emojis, cirílico, árabe, chino, etc. se sustituyen por `?`.
- mDNS funciona solo dentro de la red local (misma VLAN/segmento).
- El ESP32 no soporta WiFi 5 GHz.
- El servidor HTTP es básico: una petición a la vez, sin autenticación. No exponer a internet.
- El texto se envía por GET y queda en el historial/serial; para un despliegue real se recomendaría POST + contraseña.

---

## Integración continua

`.github/workflows/build.yml` compila **los dos sketches** en cada `push`, `pull_request` y ejecución manual:

1. Instala `arduino-cli`, el core ESP32 4.0.0 y las librerías `MD_MAX72XX` / `MD_Parola`.
2. Copia `config.h.example` a `config.h` dentro de la CI (no hay secretos en el repo).
3. Ejecuta `arduino-cli compile` para el firmware principal y para el ejemplo sin WiFi.

Así cualquier cambio que rompa la compilación se detecta antes de grabar la placa. Para probarlo en local:

```bash
cp firmware/matrixled-esp32/config.h.example firmware/matrixled-esp32/config.h
arduino-cli compile --fqbn esp32:esp32:esp32 firmware/matrixled-esp32
arduino-cli compile --fqbn esp32:esp32:esp32 examples/matriz8x32_esp32_no_http
```

---

## Licencia

[MIT](LICENSE) — Copyright (c) 2026 Diego J. González.
