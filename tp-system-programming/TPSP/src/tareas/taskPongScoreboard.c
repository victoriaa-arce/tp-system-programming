#include "task_lib.h"

#define WIDTH TASK_VIEWPORT_WIDTH
#define HEIGHT TASK_VIEWPORT_HEIGHT

#define SHARED_SCORE_BASE_VADDR (PAGE_ON_DEMAND_BASE_VADDR + 0xF00)
#define CANT_PONGS 3

void task(void) {
    screen pantalla;
    
    while (true) {
        // Limpiar la pantalla
        task_draw_box(pantalla, 0, 0, WIDTH, HEIGHT, ' ', C_BG_BLACK);
        
        // Titulo del scoreboard
        task_print(pantalla, "PONG SCOREBOARD", WIDTH/2 - 7, 1, C_FG_WHITE | C_BG_BLUE);
        
        // Mostrar los puntajes de cada instancia de Pong
        for (int i = 0; i < CANT_PONGS; i++) {
            // Calcular la direccion de memoria para esta tarea
            uint32_t* task_scores = (uint32_t*)(SHARED_SCORE_BASE_VADDR + (i * sizeof(uint32_t) * 2));
            
            // Leer los puntajes del jugador 1 y jugador 2
            uint32_t player1_score = task_scores[0];
            uint32_t player2_score = task_scores[1];
            
            // Mostrar informacion de la tarea
            task_print(pantalla, "Tarea", 2, 4 + i * 4, C_FG_CYAN);
            task_print_dec(pantalla, i, 1, 8, 4 + i * 4, C_FG_CYAN);
            task_print(pantalla, ":", 9, 4 + i * 4, C_FG_WHITE);
            
            // Mostrar puntajes
            task_print(pantalla, "P1:", 2, 5 + i * 4, C_FG_LIGHT_BLUE);
            task_print_dec(pantalla, player1_score, 3, 6, 5 + i * 4, C_FG_LIGHT_CYAN);
            
            task_print(pantalla, "P2:", 12, 5 + i * 4, C_FG_LIGHT_RED);
            task_print_dec(pantalla, player2_score, 3, 16, 5 + i * 4, C_FG_BROWN);
            
            // Mostrar quien va ganando
            if (player1_score > player2_score) {
                task_print(pantalla, "P1 GANA!", 22, 5 + i * 4, C_FG_GREEN);
            } else if (player2_score > player1_score) {
                task_print(pantalla, "P2 GANA!", 22, 5 + i * 4, C_FG_GREEN);
            } else {
                task_print(pantalla, "EMPATE", 22, 5 + i * 4, C_FG_MAGENTA);
            }
        }
        
        // Instrucciones
        task_print(pantalla, "ESC: Salir", 2, HEIGHT - 2, C_FG_LIGHT_GREY);
        
        // Actualizar la pantalla
        syscall_draw(pantalla);
        
        // Esperar un poco antes de actualizar
        task_sleep(100);
        
        // Salir si se presiona ESC
        if (ENVIRONMENT->keyboard.escape) {
            break;
        }
    }
}