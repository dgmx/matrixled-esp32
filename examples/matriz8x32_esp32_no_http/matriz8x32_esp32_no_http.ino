#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW //Módulo a usar para el control de led FC16
#define MAX_DEVICES 4                     //Número de matrices 8x8 conectadas

#define CLK_PIN 13     // CLK PIN 13 para Arduino PIN 18 para ESP32
#define DATA_PIN 11    //DIN PIN 11 para Arduino PIN 23 para ESP32
#define CS_PIN 10      // CS PIN 10 para Arduino PIN 15 para ESP32
MD_Parola P = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
struct animacion
{
textEffect_t anim_in; 
textEffect_t anim_out;
const char * textOut;     // Texto en display
uint16_t speed;           // Velocidad
uint16_t pause;           // Pausa
textPosition_t just;
};
animacion lista[] = //Lista de acciones sobre texto presentado en la matriz
{
{ PA_SCROLL_LEFT, PA_SCROLL_LEFT , "Saludos Saludos ", 4, 0, PA_LEFT },
{ PA_SCROLL_RIGHT, PA_SCROLL_RIGHT, " amigos nuestros para", 4, 0 , PA_CENTER},
{ PA_SCROLL_LEFT, PA_SCROLL_LEFT ,"Makers", 5, 0 ,PA_LEFT},
{ PA_SCROLL_DOWN_RIGHT, PA_SCROLL_DOWN_RIGHT, "LIVE", 4, 2 , PA_CENTER},
{ PA_SCROLL_DOWN_LEFT, PA_SCROLL_DOWN_LEFT ,"Hasta", 4, 2 ,PA_LEFT},
{ PA_SCROLL_UP_RIGHT, PA_SCROLL_UP_RIGHT, "Luego", 4, 2 ,PA_RIGHT},
};
void setup() {
P.begin();
for (uint8_t i=0; i<ARRAY_SIZE(lista); i++)
{
lista[i].speed *= P.getSpeed(); lista[i].pause *= 1000;//Velocidad transición del texto
}
}
void loop() {
static uint8_t i = 0;   //Se establece índice de acciones al texto
if (P.displayAnimate()) //Animación y regresa a valor "true "cuando animación es completa
{
if (i == ARRAY_SIZE(lista))i = 0; // Reinicia el índice de acciones
P.displayText(lista[i].textOut, lista[i].just, lista[i].speed,
lista[i].pause, lista[i].anim_in, lista[i].anim_out);
delay(1000);
i++; // Avance en el índice de acciones al texto
}
}