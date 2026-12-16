# Esquema de pines y cableado

## Vista rápida

![Esquema de conexión ESP32 a 4 módulos 8x8](pinout.svg)

## Tabla de pines

| ESP32 DevKit V1 | Señal | Módulos MAX7219 | Comentario |
|---|---|---|---|
| **GPIO 18** | `CLK` / `SCK` | `CLK` de los 4 módulos (bus compartido) | SCK del VSPI por hardware |
| **GPIO 23** | `DIN` / `MOSI` | `DIN` del módulo 1 | El `DOUT` del módulo 1 va al `DIN` del 2, etc. |
| **GPIO 21** | `CS` / `LOAD` | `CS` de los 4 módulos (bus compartido) | Se pasa como primer parámetro al constructor |
| **GPIO 19** | `MISO` | Sin conectar | El MAX7219 no devuelve datos; no se usa |
| **5 V externo** | `VCC` | `VCC` de los 4 módulos | Fuente externa ≥ 2 A, **no** el pin 5V del ESP32 |
| **GND** | `GND` | `GND` de los 4 módulos | Masa común entre fuente, ESP32 y matriz |

> **Detalle que confunde mucho:** en el sketch aparecen `CLK_PIN 18`, `DATA_PIN 23` y `CS_PIN 21`. Están ahí para el constructor **SPI por software**, que está **comentado**. El constructor activo es el de **hardware SPI**:

```cpp
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
```

Como solo se le pasa `CS_PIN`, la librería usa los pines por defecto del VSPI del ESP32: **SCK=18, MOSI=23, MISO=19**. Por eso `CLK_PIN`/`DATA_PIN` no afectan al montaje actual. Si quieres usar otros pines, descomenta el constructor por software:

```cpp
MD_Parola P = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
```

y comenta el de hardware (no puedes tener los dos activos a la vez).

## Diagrama ASCII

```text
        ESP32 DevKit V1                           Convertidor                    Matriz 8x32 (4 x MAX7219 FC16)
        ┌───────────────┐                     3.3V -> 5V (opcional)        ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐
        │               │                        ┌───────────┐            │  #1  │  │  #2  │  │  #3  │  │  #4  │
        │  GPIO 19      │  MISO (sin uso)        │           │            │      │  │      │  │      │  │      │
        │  GPIO 18  ────┼───────────────────────►│ CLK       ├───────────► │ CLK  │  │ CLK  │  │ CLK  │  │ CLK  │
        │  GPIO 23  ────┼───────────────────────►│ DIN/MOSI  ├───────────► │ DIN  │  │ DIN  │  │ DIN  │  │ DIN  │
        │  GPIO 21  ────┼───────────────────────►│ CS        ├───────────► │ CS   │  │ CS   │  │ CS   │  │ CS   │
        │               │                        └───────────┘            │ DOUT ├──►│ DOUT ├──►│ DOUT ├─►(fin) │
        │  USB 5V       │  alimenta ESP32                                  └──┬───┘  └──┬───┘  └──┬───┘  └──┬───┘
        │  GND      ────┼────────────────────────────────────────────────────┴───────┴───────┴───────┘  GND
        └───────────────┘                                                 VCC ───────┴───────┴───────┴─────── 5V ext.

        Bus CLK y CS: compartidos por los 4 módulos.
        Datos: ESP32 -> DIN del módulo 1 -> DOUT -> DIN del 2 -> DOUT -> DIN del 3 -> DOUT -> DIN del 4.
```

## Orden de cableado recomendado

1. **Masa primero.** Conecta `GND` del ESP32, el `GND` de la fuente de 5 V y el `GND` de los 4 módulos. Sin esto no verás nada fiable.
2. **Alimentación de la matriz.** `+5 V` de la fuente a los 4 pines `VCC`. Comprueba con un multímetro que no haya cortes entre 5 V y GND.
3. **Bus CLK.** GPIO 18 → `CLK` del módulo 1 → `CLK` del 2 → `CLK` del 3 → `CLK` del 4.
4. **Bus CS.** GPIO 21 → `CS`/`LOAD` de los 4 módulos.
5. **Cadena de datos.** GPIO 23 → `DIN` del módulo 1; `DOUT` del 1 → `DIN` del 2; `DOUT` del 2 → `DIN` del 3; `DOUT` del 3 → `DIN` del 4.
6. **Nivel lógico (si lo usas).** Intercala el convertidor en las tres líneas de señal (`CLK`, `DIN`, `CS`), alimentado por ambos lados (3.3 V y 5 V). Las masas de ambos lados van unidas.
7. **Alimenta el ESP32 por USB** y abre el monitor serie.

## Comprobar el orden de los módulos

`MD_MAX72XX` con `FC16_HW` espera que el **primer módulo** (el que recibe `DIN` del ESP32) quede a la **izquierda** cuando miras la matriz de frente. Si el texto sale al revés o empieza por el módulo equivocado:

- cambia el orden físico de los módulos en la cadena, o
- cambia `HARDWARE_TYPE` por `MD_MAX72XX::PAROLA_HW` / `GENERIC_HW` según tu módulo.

## Si usas menos o más módulos

```cpp
#define MAX_DEVICES 4   // 4 módulos = 32 columnas
```

Pon `2` para 8×16 o `8` para 8×64. La dirección `PA_RIGHT`/`PA_LEFT`, el efecto y la velocidad no cambian; solo cambia el ancho útil y el consumo.

## Consumo orientativo

| Situación | Corriente aproximada |
|---|---|
| Matriz en reposo / poco texto | 100–300 mA |
| Texto desplazándose, intensidad media | 400–900 mA |
| Muchas columnas encendidas + intensidad alta | > 1 A |

Por eso la fuente de 5 V recomendada es de **2 A**. El ESP32 por USB consume aparte (típicamente 100–250 mA con WiFi activo).

## Caja / montaje mecánico

Modelo de caja impresa en 3D para los 4 módulos: [thing:4655690](https://www.thingiverse.com/thing:4655690).

Antes de imprimir, comprueba que las medidas del modelo encajan con tus módulos FC16 (separación de taladros y grosor de la placa). Deja libre la entrada de los cables `DIN`, `CLK`, `CS`, `VCC` y `GND`, y ventilación si vas a dejar la matriz encendida mucho rato.

---

Volver al [README](../README.md).
