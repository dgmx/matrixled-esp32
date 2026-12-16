# UTF-8, Latin-1 y la fuente de la matriz

Este documento explica el problema de los «caracteres raros» y la solución aplicada, con el recorrido byte a byte.

---

## 1. El síntoma

Al escribir `á` en el formulario, la matriz mostraba algo parecido a **`Ã¡`** (o directamente un hueco). En cambio, las letras sin acento se veían bien.

La causa no está en la matriz ni en el WiFi: está en que **tres capas usan codificaciones distintas**.

| Capa | Codificación que usa |
|---|---|
| Navegador / JavaScript | UTF-8 |
| URL (`%XX`) | UTF-8 porcentual |
| Fuente de `MD_MAX72XX` | Latin-1 (ISO-8859-1), un byte por glifo |

---

## 2. Qué es UTF-8 y qué es Latin-1

### UTF-8

Representa cada punto de código Unicode con 1 a 4 bytes:

| Carácter | Unicode | Bytes UTF-8 | En la URL |
|---|---|---|---|
| `A` | U+0041 | `41` | `A` |
| `á` | U+00E1 | `C3 A1` | `%C3%A1` |
| `é` | U+00E9 | `C3 A9` | `%C3%A9` |
| `ñ` | U+00F1 | `C3 B1` | `%C3%B1` |
| `¡` | U+00A1 | `C2 A1` | `%C2%A1` |
| `€` | U+20AC | `E2 82 AC` | `%E2%82%AC` |
| `😀` | U+1F600 | `F0 9F 98 80` | `%F0%9F%98%80` |

### Latin-1 (ISO-8859-1)

Representa los 256 primeros puntos de código con **un solo byte**:

| Carácter | Byte | Hex |
|---|---|---|
| `á` | 225 | `E1` |
| `é` | 233 | `E9` |
| `í` | 237 | `ED` |
| `ó` | 243 | `F3` |
| `ú` | 250 | `FA` |
| `ñ` | 241 | `F1` |
| `¿` | 191 | `BF` |
| `¡` | 161 | `A1` |
| `ü` | 252 | `FC` |

---

## 3. Por qué salía `Ã¡`

El decodificador antiguo hacía esto:

```cpp
if ((*pStart == '%') && isxdigit(*(pStart + 1)))
{
  char c = 0;
  pStart++;
  c += (htoi(*pStart++) << 4);   // 0xC3
  c += htoi(*pStart++);          // 0xA1
  *psz++ = c;
}
```

Es decir, convertía **cada `%XX` en un byte independiente**. Como `á` son dos bytes (`C3 A1`), el buffer acababa conteniendo:

```text
0xC3  0xA1
  Ã     ¡
```

Y la fuente de la matriz tiene glifos para esos dos códigos Latin-1: `Ã` en 195 y `¡` en 161. Resultado: se ve `Ã¡` en vez de `á`. Eso es el *mojibake* clásico.

---

## 4. La fuente de MD_MAX72XX

`MD_MAX72XX` trae una fuente de 8 bits de alto por columna con un rango de códigos 0–255. En `MD_MAX72xx_font.cpp` se pueden ver, por ejemplo:

```cpp
225, // 'á Latin Small Letter A with acute'
233, // 'é Latin Small Letter E with acute'
237, // 'í Latin Small Letter I with acute'
243, // 'ó Latin Small Letter O with acute'
250, // 'ú Latin Small Letter U with acute'
241, // 'ñ Latin Small Letter N with tilde'
191, // '¿ Inverted Question Mark'
161, // '¡ Inverted Exclamation Mark'
```

`MD_Parola` recorre el texto con un `uint8_t`, así que un byte `0xE1` llega intacto a `getFontCharOffset(225)` y se dibuja la `á`. **La matriz sí puede mostrar acentos**; solo hay que darle el byte correcto.

---

## 5. La solución: decodificar UTF-8 → Latin-1

El decodificador nuevo hace tres cosas:

1. Lee bytes de la URL (`%XX` o literales) con `nextUrlByte()`.
2. Si el byte es ≥ 0x80, lee los bytes de continuación y reconstruye el **punto de código Unicode**.
3. Si el punto de código cabe en Latin-1 (`<= 0xFF`), lo escribe como **un solo byte**. Si no, escribe `?`.

### Ejemplo: `á`

URL: `%C3%A1`

```text
b  = 0xC3                         -> UTF-8 de 2 bytes
b2 = 0xA1
cp = ((0xC3 & 0x1F) << 6) | (0xA1 & 0x3F)
   = (0x03 << 6) | 0x21
   = 0xC0 | 0x21
   = 0xE1                         -> 225 decimal -> 'á' en Latin-1
```

Se escribe `0xE1` en `newMessage`. La matriz dibuja `á`. Correcto.

### Ejemplo: `ñ`

URL: `%C3%B1`

```text
cp = (0x03 << 6) | 0x31 = 0xF1 = 241 -> 'ñ'
```

### Ejemplo: `¡`

URL: `%C2%A1`

```text
cp = (0x02 << 6) | 0x21 = 0xA1 = 161 -> '¡'
```

### Ejemplo: `€` (no representable)

URL: `%E2%82%AC` → UTF-8 de 3 bytes → `cp = 0x20AC = 8364`. Como `8364 > 255`, se escribe `?`. La fuente no tiene ese glifo, así que es preferible un signo de interrogación a un carácter aleatorio.

### Ejemplo: emoji

URL: `%F0%9F%98%80` → UTF-8 de 4 bytes. El código consume las 3 continuaciones y fuerza `cp = 0x100` para que también salga `?`.

---

## 6. Tres detalles que importan

### 6.1 `encodeURIComponent` en el navegador

El JS hace:

```js
"&MSG=" + encodeURIComponent(msg)
```

Así el navegador envía UTF-8 porcentual de forma predeterminada, sin depender de la codificación de la página. Además, `encodeURIComponent` codifica `/` y `&`, que son los separadores del protocolo casero (`/&SD=`, `/&I=`…). Sin esto, un mensaje como `A/B&C` rompería el parseo.

### 6.2 `charset=utf-8` en dos sitios

- `<meta charset="UTF-8">` dentro del HTML: para que los textos «Computación y Robótica», «Rápido», etc. se vean bien en el navegador.
- `Content-Type: text/html; charset=utf-8` en la respuesta HTTP: para que el navegador no adivine otra codificación.

Esto **no arregla la matriz** por sí solo; arregla la web. La matriz se arregla con el decodificador.

### 6.3 El mensaje inicial no pasa por el decodificador

```cpp
strcpy(curMessage, "Computaci\363n y Rob\363tica");
```

Como `curMessage` se copia directo a `MD_Parola`, hay que escribir ya bytes Latin-1. `\363` es octal = 0xF3 = `ó`. Si se pusiera `"Computación"` literal (UTF-8 en el archivo), los bytes `C3 B3` se interpretarían por separado y se vería `ComputaciÃ³n`.

Para convertir un texto a escapes octales:

| Letra | Byte Latin-1 | Octal |
|---|---|---|
| á | E1 | `\341` |
| é | E9 | `\351` |
| í | ED | `\355` |
| ó | F3 | `\363` |
| ú | FA | `\372` |
| ñ | F1 | `\361` |
| ¿ | BF | `\277` |
| ¡ | A1 | `\241` |

---

## 7. Comprobación realizada

Se envió la petición equivalente a la del formulario:

```text
GET /&MSG=%C3%A1%20%C3%A9%20%C3%AD%20%C3%B3%20%C3%BA%20%C3%B1/&SD=L/&I=0/&SP=40 HTTP/1.1
```

Salida del monitor serie (los bytes de `newMessage` se leyeron como Latin-1):

```text
New Msg:
á é í ó ú ñ
```

Bytes recibidos en el buffer: `E1 20 E9 20 ED 20 F3 20 FA 20 F1` — exactamente los que la fuente espera.

---

## 8. Si necesitas caracteres fuera de Latin-1

Tres opciones:

1. **Sustituir por equivalente ASCII**: `é→e`, `ñ→n`, `¿→?`. Se pierde el acento pero se lee mejor que `?`.
2. **Crear una fuente personalizada** con `MD_MAX72XX::fontType_t` y `P.setFont(miFuente)`, usando el [Font Builder](https://github.com/MajicDesigns/MD_MAX72XX/tree/master/Font%20Builder) incluido en la librería. Así puedes añadir glifos en los códigos 149–159, que están libres.
3. **Cambiar de librería/display** (por ejemplo una matriz con controladora que soporte Unicode).

---

Volver al [README](../README.md).
