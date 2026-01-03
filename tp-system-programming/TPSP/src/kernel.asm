; ** por compatibilidad se omiten tildes **
; ==============================================================================
; TALLER System Programming - Arquitectura y Organizacion de Computadoras - FCEN
; ==============================================================================

global start
%include "print.mac"........................
;   - Agreguen declaraciones extern según vayan necesitando
extern GDT_DESC ;gdt
extern IDT_DESC ;idt

extern screen_draw_layout ; limpio la pantalla

;pic
extern pic_reset
extern pic_enable
extern pic_disable
extern idt_init

;mmu
extern mmu_init_kernel_dir

;tss
extern tss_init
extern tasks_screen_draw
extern sched_init
extern tasks_init

%define BIT_PG 0x80000000
%define KERNEL_PAGE_DIR 0x00025000
;   - Definan correctamente estas constantes cuando las necesiten
;0x08 porque es el indice 1 << 3
%define CS_RING_0_SEL 0x08 
;0x18 porque es el indice 3 << 3  
%define DS_RING_0_SEL 0x18   

%define TSS_INITIAL_SELECTOR (11 << 3)
%define TSS_IDLE_SELECTOR    (12 << 3)


BITS 16
;; Saltear seccion de datos
jmp start

;;
;; Seccion de datos.
;; -------------------------------------------------------------------------- ;;
start_rm_msg db     'Iniciando kernel en Modo Real'
start_rm_len equ    $ - start_rm_msg

start_pm_msg db     'Iniciando kernel en Modo Protegido'
start_pm_len equ    $ - start_pm_msg

;;
;; Seccion de código.
;; -------------------------------------------------------------------------- ;;

;; Punto de entrada del kernel.
BITS 16
start:
    ; ==============================
    ; ||  Salto a modo protegido  ||
    ; ==============================

    ; Deshabilitar interrupciones (Parte 1: Pasake a modo protegido)
    cli ; deshabilita interrupciones
    ; Cambiar modo de video a 80 X 50
    mov ax, 0003h
    int 10h ; set mode 03h
    xor bx, bx
    mov ax, 1112h
    int 10h ; load 8x8 font

    ; Imprimir mensaje de bienvenida - MODO REAL (Parte 1: Pasake a modo protegido)
    ; (revisar las funciones definidas en print.mac y los mensajes se encuentran en la
    ; sección de datos)
    print_text_rm start_rm_msg, start_rm_len, 0x5, 40, 25

    ; Habilitar A20 (Parte 1: Pasake a modo protegido)
    ; (revisar las funciones definidas en a20.asm)
    call A20_enable
    
    ; los defines para la GDT en defines.h y las entradas de la GDT en gdt.c
    pre_lgdt:;las etiquetas son para hacer brakes y debugear (nomesalio)
    nop
    ; Cargar la GDT (Parte 1: Pasake a modo protegido)
    lgdt[GDT_DESC] ;¡¡CONSULTAR NO ME QUEDA EN CLARO POR QUE ES ESTA DIRECCION
    post_lgdt:
    nop

    ; Setear el bit PE del registro CR0 (Parte 1: Pasake a modo protegido)
    mov eax, CR0
    or eax, 1
    mov CR0, eax

    ; Saltar a modo protegido (far jump) (Parte 1: Pasake a modo protegido)
    ; (recuerden que un far jmp se especifica como jmp CS_selector:address)
    ; Pueden usar la constante CS_RING_0_SEL definida en este archivo
    jmp CS_RING_0_SEL:modo_protegido


BITS 32
modo_protegido:
    ; (Parte 1: Pasake a modo protegido) - A partir de aca, todo el codigo se va a ejectutar en modo protegido
    ; Establecer selectores de segmentos DS, ES, GS, FS y SS en el segmento de datos de nivel 0
    ; Pueden usar la constante DS_RING_0_SEL definida en este archivo
    mov ax, DS_RING_0_SEL
    mov DS, ax
    mov ES, ax
    mov GS, ax
    mov FS, ax
    mov SS, ax
    ; Establecer el tope y la base de la pila (Parte 1: Pasake a modo protegido)
    mov ESP, 0x250000
    mov EBP, ESP

    ; Imprimir mensaje de bienvenida - MODO PROTEGIDO (Parte 1: Pasake a modo protegido)
    print_text_pm start_pm_msg, start_pm_len, 0x6, 40, 25

    ; - Inicializar pantalla (Parte 1: Pasake a modo protegido)
    call screen_draw_layout
    
    ; ===================================
    ; ||     (Parte 3: Paginación)     ||
    ; ===================================
    ;   - Inicializar el directorio de paginas
    call mmu_init_kernel_dir
    

    ;   - Cargar directorio de paginas 
    mov eax, KERNEL_PAGE_DIR
    mov CR3, eax
    ;   - Habilitar paginacion 
    mov eax, cr0
    or eax, BIT_PG
    mov cr0, eax 
    ; ========================
    ; ||  (Parte 4: Tareas) ||
    ; ========================

    ;   - reemplazar la implementacion de la interrupcion 88 (ver comentarios en isr.asm)
    ;   - las funciones en tss.c
    ;    - Inicializar tss
    call tss_init

    ;   - Inicializar el scheduler
    call sched_init
    ;   - Inicializar las tareas
    call tasks_init

    ; ===================================
    ; ||   (Parte 2: Interrupciones)   ||
    ; ===================================

    ; las funciones en idt.c
    call idt_init
    ; Inicializar y cargar la IDT
    lidt [IDT_DESC]

    ; - Reiniciar y habilitar el controlador de interrupciones (ver pic.c)
    call pic_reset
    call pic_enable
    sti

    ; - Rutinas de atención de reloj, teclado, e interrupciones 88 y 89 (en isr.asm)
    


    ;   (Parte 4: Tareas)- Cargar tarea inicial
    call tasks_screen_draw
    mov ax, TSS_INITIAL_SELECTOR
    ltr ax


    ;   - Habilitar interrupciones (!! en etapas posteriores, evaluar si se debe comentar este código !!)

    ; NOTA: Pueden chequear que las interrupciones funcionen forzando a que se
    ;       dispare alguna excepción (lo más sencillo es usar la instrucción
    ;       `int3`)
    ;int3

    ;   - Probar Sys_call (para etapas posteriores, comentar este código)

    ;   - Probar generar una excepción (para etapas posteriores, comentar este código)
    
    ; ========================
    ; ||  (Parte 4: Tareas)  ||
    ; ========================
    
    ;   - Inicializar el directorio de paginas de la tarea de prueba

    ;   - Cargar directorio de paginas de la tarea

    ;   - Restaurar directorio de paginas del kernel

    ;   - Saltar a la primera tarea: Idle
    jmp TSS_IDLE_SELECTOR:0

    ; Ciclar infinitamente 
    mov eax, 0xFFFF
    mov ebx, 0xFFFF
    mov ecx, 0xFFFF
    mov edx, 0xFFFF
    jmp $

;; -------------------------------------------------------------------------- ;;

%include "a20.asm"
