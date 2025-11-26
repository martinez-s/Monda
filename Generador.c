#include <18F4550.h>
#device ADC=10
// CAMBIO 1: Usamos fusibles estándar (HS) sin el lío del PLL de USB
#fuses HS, NOWDT, NOPROTECT, NOLVP, NODEBUG, NOBROWNOUT, PUT
// CAMBIO 2: Bajamos a 20MHz para estabilidad total
#use delay(clock=20000000)

// --- 1. CONFIGURACIÓN DE PANTALLA ---
#define GLCD_CS1     PIN_E0
#define GLCD_CS2     PIN_E1
#define GLCD_DI      PIN_C0
#define GLCD_RW      PIN_C1
#define GLCD_E       PIN_C2
#define GLCD_RST     PIN_C4

#include <HDM64GS12.c> 
#include <graphics.c> 

// --- 2. TABLAS DE ONDAS ---
const int seno[32] = {
   128, 152, 176, 198, 217, 233, 245, 252, 255, 252, 245, 233, 217, 198, 176, 152, 
   128, 103, 80,  58,  39,  23,  11,  4,   0,   4,   11,  23,  39,  58,  80,  103
};

const int triangulo[32] = {
   0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240,
   255, 240, 224, 208, 192, 176, 160, 144, 128, 112, 96, 80, 64, 48, 32, 16
};

// Variables Globales
int tipo_onda = 0; 
int indice = 0;    

// --- 3. INTERRUPCIÓN ---
#INT_TIMER0
void  timer0_isr(void) 
{
   set_timer0(100); 
   
   if(tipo_onda == 0) { // SENOIDAL
      output_b(seno[indice]);
   }
   else if(tipo_onda == 1) { // TRIANGULAR
      output_b(triangulo[indice]);
   }
   else if(tipo_onda == 2) { // CUADRADA
      if(indice < 16) output_b(255); else output_b(0);
   }
   else if(tipo_onda == 3) { // DC CONSTANTE
      output_b(128); 
   }
   
   indice++;
   if(indice > 31) indice = 0; 
}

// --- 4. FUNCIÓN PARA DIBUJAR EL MENÚ ---
void dibujar_menu(int seleccion) {
   glcd_fillscreen(OFF); 
   glcd_rect(0, 0, 127, 63, NO, ON); 
   
   // AQUI ESTABA EL ERROR: Agregamos (char*) antes de cada comilla
   glcd_text57(30, 3, (char*)"GENERADOR", 1, ON);
   
   glcd_text57(10, 20, (char*)"1. Senoidal", 1, ON);
   glcd_text57(10, 30, (char*)"2. Triangular", 1, ON);
   glcd_text57(10, 40, (char*)"3. Cuadrada", 1, ON);
   glcd_text57(10, 50, (char*)"4. DC (Fija)", 1, ON);
   
   glcd_text57(2, 20 + (seleccion * 10), (char*)">", 1, ON);
}

void main() {
  int menu_pos = 0; 
   
   // --- ESTA LÍNEA ES OBLIGATORIA ---
   setup_adc_ports(NO_ANALOGS); 
   // ---------------------------------

   set_tris_b(0x00);
   set_tris_d(0x00); 
   set_tris_a(0xFF);
   
   glcd_init(ON); 
   setup_timer_0(RTCC_INTERNAL|RTCC_DIV_32);
   enable_interrupts(INT_TIMER0);
   enable_interrupts(GLOBAL);

   dibujar_menu(menu_pos);

   while(true) {
      // BOTÓN ARRIBA (RA0)
      if(input(PIN_A0) == 0) { 
         menu_pos--; 
         if(menu_pos < 0) menu_pos = 3; 
         dibujar_menu(menu_pos); 
         delay_ms(200); 
      }
      
      // BOTÓN ABAJO (RA1)
      if(input(PIN_A1) == 0) { 
         menu_pos++;
         if(menu_pos > 3) menu_pos = 0; 
         dibujar_menu(menu_pos);
         delay_ms(200); 
      }
      
      // BOTÓN ENTER (RA2)
      if(input(PIN_A2) == 0) {
         tipo_onda = menu_pos;
         
         glcd_rect(0, 0, 127, 63, YES, OFF); 
         delay_ms(50);
         dibujar_menu(menu_pos);
         
         while(input(PIN_A2) == 0); 
      }
   }
}
