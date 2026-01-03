/* ** por compatibilidad se omiten tildes **
================================================================================
 TALLER System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Rutinas del controlador de interrupciones.
*/
#include "pic.h"

#define PIC1_PORT 0x20
#define PIC2_PORT 0xA0

static __inline __attribute__((always_inline)) void outb(uint32_t port,
                                                         uint8_t data) {
  __asm __volatile("outb %0,%w1" : : "a"(data), "d"(port));
}
void pic_finish1(void) { outb(PIC1_PORT, 0x20); }
void pic_finish2(void) {
  outb(PIC1_PORT, 0x20);
  outb(PIC2_PORT, 0x20);
}

// implementar pic_reset()
void pic_reset() {
   // ICW1: iniciar secuencia de inicialización
  outb(PIC1_PORT, 0x11);
  outb(PIC2_PORT, 0x11);

  // ICW2: vector base (PIC1=0x20, PIC2=0x28)
  outb(PIC1_PORT + 1, 0x20);
  outb(PIC2_PORT + 1, 0x28);

  // ICW3: configuración de encadenamiento
  outb(PIC1_PORT + 1, 0x04); // PIC2 conectado a IRQ2 de PIC1
  outb(PIC2_PORT + 1, 0x02); // PIC2 es esclavo en IRQ2

  // ICW4: modo 8086
  outb(PIC1_PORT + 1, 0x01);
  outb(PIC2_PORT + 1, 0x01);
}

void pic_enable() {
  outb(PIC1_PORT + 1, 0x00);
  outb(PIC2_PORT + 1, 0x00);
}

void pic_disable() {
  outb(PIC1_PORT + 1, 0xFF);
  outb(PIC2_PORT + 1, 0xFF);
}
