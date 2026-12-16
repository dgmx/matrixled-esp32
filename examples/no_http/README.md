# Ejemplo: matriz sin WiFi ni HTTP

Sketch mínimo para comprobar el cableado y los módulos MAX7219 antes de añadir red, servidor, UTF-8 o mDNS.

Muestra una lista de frases fijas con distintos efectos:

| Frase | Efecto |
|---|---|
| `Saludos Saludos` | Scroll izquierda |
| `amigos nuestros para` | Scroll derecha |
| `Makers` | Scroll izquierda |
| `LIVE` | Scroll diagonal abajo-derecha |
| `Hasta` | Scroll diagonal abajo-izquierda |
| `Luego` | Scroll diagonal arriba-derecha |

## Uso

1. Cablea según [docs/pinout.md](../../docs/pinout.md).
2. Abre `matriz8x32_esp32_no_http.ino` con Arduino IDE.
3. Selecciona placa **ESP32 Dev Module** y sube.
4. Si ves las frases desplazarse, el hardware está bien. Pasa al [sketch principal](../../firmware/matrixled-esp32/matrixled-esp32.ino).

## Estructura `struct animacion`

```cpp
struct animacion
{
  textEffect_t anim_in;   // efecto de entrada
  textEffect_t anim_out;  // efecto de salida
  const char * textOut;   // texto
  uint16_t speed;         // velocidad (multiplicador)
  uint16_t pause;         // pausa en segundos
  textPosition_t just;    // alineación: PA_LEFT / PA_CENTER / PA_RIGHT
};
```

En `setup()` se normalizan los valores:

```cpp
lista[i].speed *= P.getSpeed();
lista[i].pause *= 1000;
```

`P.getSpeed()` devuelve el valor por defecto de la librería (40 ms), así que `speed = 4` se convierte en 160 ms por frame. La pausa pasa de segundos a milisegundos.

En `loop()`:

```cpp
if (P.displayAnimate())
{
  if (i == ARRAY_SIZE(lista)) i = 0;
  P.displayText(lista[i].textOut, lista[i].just, lista[i].speed,
                lista[i].pause, lista[i].anim_in, lista[i].anim_out);
  delay(1000);
  i++;
}
```

`displayAnimate()` devuelve `true` cuando la animación anterior terminó; ahí se carga la siguiente.

## Pines usados en este ejemplo

| Pin | Valor | Nota |
|---|---|---|
| `CLK_PIN` | 13 | Comentado en el sketch: se usa SPI hardware |
| `DATA_PIN` | 11 | Comentado en el sketch |
| `CS_PIN` | 10 | ¡Ojo! En este ejemplo es 10, no 21 |

El constructor activo es `MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES)` con SPI hardware. En el ESP32 los pines por defecto del VSPI siguen siendo **SCK=18 y MOSI=23**, pero `CS` se pasa explícitamente como **10**. Si quieres usar el mismo cableado que el proyecto principal, cambia `CS_PIN` a **21** en este ejemplo.

> Es habitual encontrarse este sketch copiado de un ejemplo para Arduino, donde 13/11/10 son SPi por software. Por eso los comentarios dicen «para Arduino PIN 18 para ESP32». Asegúrate de saber qué constructor está activo antes de cambiar pines.
