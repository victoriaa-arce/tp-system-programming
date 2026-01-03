/* ** por compatibilidad se omiten tildes **
================================================================================
 TRABAJO PRACTICO 3 - System Programming - ORGANIZACION DE COMPUTADOR II - FCEN
================================================================================

  Definicion de funciones del manejador de memoria
*/

#include "mmu.h"
#include "i386.h"

#include "kassert.h"


static pd_entry_t* kpd = (pd_entry_t*)KERNEL_PAGE_DIR;
static pt_entry_t* kpt = (pt_entry_t*)KERNEL_PAGE_TABLE_0;

static const uint32_t identity_mapping_end = 0x003FFFFF;
static const uint32_t user_memory_pool_end = 0x02FFFFFF;

static paddr_t next_free_kernel_page = 0x100000;
static paddr_t next_free_user_page = 0x400000;

/**
 * kmemset asigna el valor c a un rango de memoria interpretado
 * como un rango de bytes de largo n que comienza en s
 * @param s es el puntero al comienzo del rango de memoria
 * @param c es el valor a asignar en cada byte de s[0..n-1]
 * @param n es el tamaño en bytes a asignar
 * @return devuelve el puntero al rango modificado (alias de s)
*/
static inline void* kmemset(void* s, int c, size_t n) {
  uint8_t* dst = (uint8_t*)s;
  for (size_t i = 0; i < n; i++) {
    dst[i] = c;
  }
  return dst;
}

/**
 * zero_page limpia el contenido de una página que comienza en addr
 * @param addr es la dirección del comienzo de la página a limpiar
*/
static inline void zero_page(paddr_t addr) {
  kmemset((void*)addr, 0x00, PAGE_SIZE);
}


void mmu_init(void) {}


/**
 * mmu_next_free_kernel_page devuelve la dirección física de la próxima página de kernel disponible. 
 * Las páginas se obtienen en forma incremental, siendo la primera: next_free_kernel_page
 * @return devuelve la dirección de memoria de comienzo de la próxima página libre de kernel
 */
paddr_t mmu_next_free_kernel_page(void) {
  paddr_t direccionPaginaDisponible = next_free_kernel_page;
  next_free_kernel_page = next_free_kernel_page + 4096;
  return (direccionPaginaDisponible);
}

/**
 * mmu_next_free_user_page devuelve la dirección de la próxima página de usuarix disponible
 * @return devuelve la dirección de memoria de comienzo de la próxima página libre de usuarix
 */
paddr_t mmu_next_free_user_page(void) {
  paddr_t direccionPaginaDisponible = next_free_user_page;
  next_free_user_page = next_free_user_page + 4096;
  return(direccionPaginaDisponible);
}

/**
 * mmu_init_kernel_dir inicializa las estructuras de paginación vinculadas al kernel y
 * realiza el identity mapping
 * @return devuelve la dirección de memoria de la página donde se encuentra el directorio
 * de páginas usado por el kernel
 */
paddr_t mmu_init_kernel_dir(void) {
  zero_page((paddr_t)kpd);
  zero_page((paddr_t)kpt);

  // definimos el pd
  kpd[0].pt = PAGE_NUMBER((paddr_t)kpt);
  kpd[0].attrs = MMU_P|MMU_W;
  for(int i = 0; i < 1024; i++){
    kpt[i].page = i;
    kpt[i].attrs = MMU_P|MMU_W;
  }
  return((paddr_t)kpd);
}

/**
 * mmu_map_page agrega las entradas necesarias a las estructuras de paginación de modo de que
 * la dirección virtual virt se traduzca en la dirección física phy con los atributos definidos en attrs
 * @param cr3 el contenido que se ha de cargar en un registro CR3 al realizar la traducción
 * @param virt la dirección virtual que se ha de traducir en phy
 * @param phy la dirección física que debe ser accedida (dirección de destino)
 * @param attrs los atributos a asignar en la entrada de la tabla de páginas
 */
void mmu_map_page(uint32_t cr3, vaddr_t virt, paddr_t phy, uint32_t attrs) {
  // 1. Extraer índices 
  pd_entry_t* page_directory;
  pt_entry_t* page_table;
  
  page_directory = (pd_entry_t*)(CR3_TO_PAGE_DIR(cr3));

  if(!(page_directory[VIRT_PAGE_DIR(virt)].attrs & MMU_P)){
    paddr_t nueva_page_table = mmu_next_free_kernel_page();
    zero_page(nueva_page_table);

    page_directory[VIRT_PAGE_DIR(virt)].pt = PAGE_NUMBER(nueva_page_table);
  }
  page_directory[VIRT_PAGE_DIR(virt)].attrs |= attrs;
   //base del page table

   page_table = (pt_entry_t*)(MMU_ENTRY_PADDR(page_directory[VIRT_PAGE_DIR(virt)].pt));
   page_table[VIRT_PAGE_TABLE(virt)].attrs = attrs;
   page_table[VIRT_PAGE_TABLE(virt)].page = PAGE_NUMBER(phy);
}

/**
 * mmu_unmap_page elimina la entrada vinculada a la dirección virt en la tabla de páginas correspondiente
 * @param virt la dirección virtual que se ha de desvincular
 * @return la dirección física de la página desvinculada
 */
paddr_t mmu_unmap_page(uint32_t cr3, vaddr_t virt) {
  pd_entry_t* page_directory;
  pt_entry_t* page_table;
  paddr_t phy;

  //Page Directory
  page_directory = (pd_entry_t*) (CR3_TO_PAGE_DIR(cr3));
  
  //Page Table
  page_table = (pt_entry_t*)(MMU_ENTRY_PADDR(page_directory[VIRT_PAGE_DIR(virt)].pt));

  phy = (paddr_t)(MMU_ENTRY_PADDR(page_table[VIRT_PAGE_TABLE(virt)].page));
  page_table[VIRT_PAGE_TABLE(virt)].attrs = 0;

  return phy;
}

#define DST_VIRT_PAGE 0xA00000
#define SRC_VIRT_PAGE 0xB00000

/**
 * copy_page copia el contenido de la página física localizada en la dirección src_addr a la página física ubicada en dst_addr
 * @param dst_addr la dirección a cuya página queremos copiar el contenido
 * @param src_addr la dirección de la página cuyo contenido queremos copiar
 *
 * Esta función mapea ambas páginas a las direcciones SRC_VIRT_PAGE y DST_VIRT_PAGE, respectivamente, realiza
 * la copia y luego desmapea las páginas. Usar la función rcr3 definida en i386.h para obtener el cr3 actual
 */
void copy_page(paddr_t dst_addr, paddr_t src_addr) {
  uint32_t cr3;
  vaddr_t src_virt_page;
  vaddr_t dst_virt_page;
  uint16_t attr;
  uint32_t* ptr_src;
  uint32_t* ptr_dst;
  //obtengo cr3
  cr3 = rcr3();
  //casteo el tipo 
  src_virt_page = (vaddr_t)SRC_VIRT_PAGE;
  dst_virt_page = (vaddr_t)DST_VIRT_PAGE;

  attr = MMU_P | MMU_U | MMU_W;
  mmu_map_page(cr3, src_virt_page, src_addr, attr);
  mmu_map_page(cr3, dst_virt_page, dst_addr, attr);

  ptr_src = (uint32_t*) src_virt_page;
  ptr_dst = (uint32_t*) dst_virt_page;

  //recorro la pg copiando
  for(int i = 0; i < 1024; i++){
    ptr_dst[i] = ptr_src[i];
  }
  mmu_unmap_page(cr3, src_virt_page);
  mmu_unmap_page(cr3, src_virt_page);
}

 /**
 * mmu_init_task_dir inicializa las estructuras de paginación vinculadas a una tarea cuyo código se encuentra en la dirección phy_start
 * @pararm phy_start es la dirección donde comienzan las dos páginas de código de la tarea asociada a esta llamada
 * @return el contenido que se ha de cargar en un registro CR3 para la tarea asociada a esta llamada
 */
paddr_t mmu_init_task_dir(paddr_t phy_start) {
  uint32_t cr3;
  pd_entry_t* page_directory;
  paddr_t task_stack_phy;

  //Creo directorio de páginas 
  cr3 = mmu_next_free_kernel_page();
  task_stack_phy = mmu_next_free_user_page();
  page_directory = (pd_entry_t*) cr3;

  //Uso region de memoria que ya está mappeada
  page_directory[0].pt = kpd[0].pt;
  page_directory[0].attrs = kpd[0].attrs;

  //Mapeo código de las tareas
  for(int i = 0; i < TASK_CODE_PAGES; i++){
    mmu_map_page(cr3, TASK_CODE_VIRTUAL + i * PAGE_SIZE, phy_start + i * PAGE_SIZE, MMU_U|MMU_P); 
  }
  //Mapeo el stack
  mmu_map_page(cr3, TASK_STACK_BASE - PAGE_SIZE, task_stack_phy, MMU_P|MMU_U|MMU_W); 
  
  // Mapeo la shared memory
  mmu_map_page(cr3, TASK_SHARED_PAGE, SHARED, MMU_P|MMU_U);
  return cr3;
}

//  : devuelve true si se atendió el page fault y puede continuar la ejecución 
// y false si no se pudo atender
bool page_fault_handler(vaddr_t virt) {
  uint32_t cr3;
  print("Atendiendo page fault...", 0, 0, C_FG_WHITE | C_BG_BLACK);
  if(!((ON_DEMAND_MEM_START_VIRTUAL <= virt)  && (virt <= ON_DEMAND_MEM_END_VIRTUAL))){
    return false;
  }
  // En caso de que si, mapear la pagina
  cr3 = rcr3();
  mmu_map_page(cr3, virt, ON_DEMAND_MEM_START_VIRTUAL, MMU_P|MMU_W|MMU_U);

  screen_draw_box(0, 0, 1, VIDEO_COLS,' ', C_BG_BLACK);
}
