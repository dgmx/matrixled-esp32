# Materiales necesarios

## BOM (bill of materials)

| Cant. | Componente | Especificación / nota |
|---:|---|---|
| 1 | ESP32 DevKit V1 | 30 pines, WiFi 2.4 GHz, USB-TTL integrado (CH340/CP2102). Sirve cualquier placa ESP32 con GPIO 18/23/21 libres |
| 4 | Módulo LED 8×8 con MAX7219 | Cableado tipo **FC16** (entrada por la izquierda, `DIN` a la izquierda del módulo). Si usas otro tipo cambia `HARDWARE_TYPE` |
| 1 | Fuente 5 V DC | ≥ 2 A recomendable para 4 módulos con varios LEDs encendidos |
| 1 | Cable USB | Para alimentar/programar el ESP32 y ver el monitor serie |
| 1 | Breadboard o regleta | Para el bus de alimentación y señales |
| ~20 | Cables dupont | Macho-macho / macho-hembra según tu montaje |
| 1 | Convertidor de nivel lógico (opcional pero recomendado) | 3.3 V ↔ 5 V, 4 canales (74HC125, 74LVC245 o bi-direccional) |
| 1 | Caja impresa en 3D o cartón (opcional) | [thing:4655690](https://www.thingiverse.com/thing:4655690): modelo para alojar los 4 módulos en línea; también sirve una caja de cartón |
| 1 | Ordenador o móvil | Con navegador y conectado a la misma red WiFi 2.4 GHz |

## Software

| Herramienta | Versión probada | Uso |
|---|---|---|
| Arduino IDE | 2.x | Editar y subir el sketch |
| o `arduino-cli` | instalado en el equipo | Compilación y subida por línea de comandos |
| ESP32 core (Espressif) | 4.0.0 | Soporte de placa y librerías WiFi/mDNS |
| MD_MAX72XX | 3.5.1 | Control de los MAX7219 y fuente de caracteres |
| MD_Parola | 3.7.5 | Animaciones de texto (scroll, invert, etc.) |

Instalación por CLI:

```bash
arduino-cli core install esp32:esp32@4.0.0
arduino-cli lib install MD_MAX72XX@3.5.1
arduino-cli lib install MD_Parola@3.7.5
```

## Alimentación: aviso importante

Cada módulo 8×8 puede llegar a encender 64 LEDs. Con 4 módulos son 256 LEDs; el MAX7219 limita corriente según `setIntensity()`, pero en pasos de texto con muchas columnas encendidas el consumo puede acercarse a 1 A o más.

- **No alimentes los 4 módulos desde el pin 5V del ESP32**: ese pin está detrás del regulador/regulador USB y no está pensado para esa corriente.
- Usa una **fuente externa de 5 V** para `VCC` de los módulos.
- **Une la masa (GND) de la fuente con el GND del ESP32**. Sin masa común, las señales no tienen referencia y la matriz mostrará basura o nada.
- El ESP32 se alimenta por su puerto USB (5 V → regulador interno 3.3 V). **Nunca inyectes 5 V en el pin `3V3`**.

## Niveles lógicos 3.3 V ↔ 5 V

El ESP32 trabaja con lógica **3.3 V**, mientras que los módulos MAX7219 suelen alimentarse a **5 V**. El dato alto del ESP32 (3.3 V) queda por debajo del `VIH` típico del MAX7219 a 5 V (≈ 3.5 V). En la práctica mucha gente lo conecta directamente y funciona, pero no es robusto: puede fallar con cables largos, temperatura o módulos concretos.

Recomendación:

- Alimentar las señales `DIN`, `CLK` y `CS` a través de un **convertidor de nivel 3.3 → 5 V**.
- Si no tienes convertidor: prueba primero directo; si ves parpadeos o caracteres incorrectos, añade el convertidor o baja la intensidad (`P.setIntensity()`).

Alternativa avanzada: alimentar los módulos a 3.3 V. Algunos funcionan, pero el MAX7219 está especificado para 4–5.5 V, así que no es la opción más segura.

## Comprobación previa antes de WiFi

Se recomienda montar y probar primero el ejemplo [sin WiFi](../examples/matriz8x32_esp32_no_http/README.md), con tres frases fijas. Así descartas problemas de cableado antes de meter WiFi, HTTP, UTF-8 y mDNS en la ecuación.

## Red

- El ESP32 solo ve redes **2.4 GHz**. Si tu router es dual-band, asegúrate de que el SSID sea de 2.4 GHz.
- Para acceder: mismo WiFi en el móvil/ordenador, y abrir `http://matriz.local/` o la IP que salga por serie.
- Si quieres que la IP no cambie, haz una **reserva DHCP por MAC** en el router. Ver [red.md](red.md).
