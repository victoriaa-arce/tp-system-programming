## Parcial Malloco
Estructuras a cambiar:

### IDT.C

    IDT_ENTRY3(90); SYSCALL MALLOCO 
    IDT_ENTRY3(91); SYSCALL CHAU

### ISR.ASM
    global _isr90
    _isr90:
        pushad 
        push eax ; en EAX viene el puntero de malloco
        call malloco
        mov [esp+offset_eax], eax
        add esp, 4
        popad
        iret
    global _isr91
    _isr91:
        pushad
        push eax
        call chau
        add esp, 4
        popad
        iret

### mmu.c

    bool page_fault_handler(vaddr_t virt){
        print("Atendiendo page fault", 0, 0, C_FG_WHITE|C_BG_BLACK);
        if(virt <= ON_DEMAND_MEM_START_VIRTUAL && ON_DEMAND_MEM_END_VIRTUAL <= virt){
            //en caso que si, mapeo
            uint32_t cr3 = rcr3();
            mmu_map_page(cr3, VIRT, ON_DEMAND_MEM_START_VIRT, MMU_P|MMU_W|MMU_U);
            return true;
        }
        // si page fault sucedio en area de malloco
        if(virt >= 0xA10C0000 && virt <= 0xA10C0000 + MAX_MEM){
            uint32_t cr3 = rcr3();
            paddr_t page = mmu_next_free_user_page();
            zero_page(page);
            mmu_map_page(cr3, VIRT, page, MMU_P|MMU_W|MMU_U)
        }
        sched_disable_task(current_task);
        for(int i = 0; i < reservas.size; i++){
            array_reservas[i].estado = 1;    x   
        }
        sched_next_task();
    }

