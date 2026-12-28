; preempt.inc - round-robin preemption on IRQ0 (ring 0, flat segments)
; Use:  call preempt_init        ; after your IDT is loaded
;       mov eax, entry / call task_spawn   (EAX=-1 if no free slot)
;       sti
PT_MAX    equ 8
PT_STACK  equ 16384

preempt_init:
    pushad
    in al, 0x21                 ; remember BIOS masks
    mov [pt_mask1], al
    in al, 0xA1
    mov [pt_mask2], al
    ; PIT is left as the BIOS set it (~18.2 Hz): pit_sleep_ms reads it
    call pic_to_pm
    ; IDT gate 0x20 (interrupt gate, current code segment)
    sub esp, 8
    sidt [esp]
    mov edi, [esp+2]
    add esp, 8
    add edi, 0x20*8
    mov eax, irq0_handler
    mov [edi], ax
    mov word [edi+2], cs
    mov word [edi+4], 0x8E00
    shr eax, 16
    mov [edi+6], ax
    ; spurious IRQ7 / IRQ15 gates
    sub edi, 0x20*8
    mov eax, irq_spurious
    mov [edi+0x27*8], ax
    mov word [edi+0x27*8+2], cs
    mov word [edi+0x27*8+4], 0x8E00
    mov [edi+0x2F*8], ax
    mov word [edi+0x2F*8+2], cs
    mov word [edi+0x2F*8+4], 0x8E00
    shr eax, 16
    mov [edi+0x27*8+6], ax
    mov [edi+0x2F*8+6], ax
    mov byte [pt_on], 1
    ; slot 0 = the code that is running now
    mov dword [pt_used], 1
    mov dword [pt_cur], 0
    popad
    ret

; PIC at 0x20/0x28, only IRQ0 open (drivers keep polling)
pic_to_pm:
    push eax
    mov ax, 0x2820
    call pic_program
    mov al, 0xFE
    out 0x21, al
    mov al, 0xFF
    out 0xA1, al
    pop eax
    ret

; call with IF=0 around any trip to real mode
pic_to_bios:
    cmp byte [pt_on], 0
    je .no
    push eax
    mov ax, 0x7008
    call pic_program
    mov al, [pt_mask1]
    out 0x21, al
    mov al, [pt_mask2]
    out 0xA1, al
    pop eax
.no:
    ret

; AL = master vector base, AH = slave vector base
pic_program:
    push eax
    mov al, 0x11
    out 0x20, al
    out 0xA0, al
    mov eax, [esp]
    out 0x21, al
    mov al, ah
    out 0xA1, al
    mov al, 4
    out 0x21, al
    mov al, 2
    out 0xA1, al
    mov al, 1
    out 0x21, al
    out 0xA1, al
    pop eax
    ret

; EAX = entry point -> EAX = slot or -1
task_spawn:
    pushfd
    cli
    push ebx
    push ecx
    push edx
    mov edx, eax
    mov ecx, 1
.find:
    cmp dword [pt_used + ecx*4], 0
    je .got
    inc ecx
    cmp ecx, PT_MAX
    jb .find
    mov eax, -1
    jmp .out
.got:
    mov eax, ecx
    inc eax
    imul eax, eax, PT_STACK
    add eax, pt_stacks          ; top of this task's stack
    sub eax, 4
    mov dword [eax], task_exit  ; "ret" from the task ends it
    sub eax, 12                 ; iretd frame: EIP, CS, EFLAGS
    mov [eax], edx
    xor ebx, ebx
    mov bx, cs
    mov [eax+4], ebx
    mov dword [eax+8], 0x202    ; IF=1
    sub eax, 32                 ; pushad frame
    mov ebx, eax
    push edi
    push ecx
    mov edi, eax
    xor eax, eax
    mov ecx, 8
    cld
    rep stosd
    pop ecx
    pop edi
    mov [pt_esp + ecx*4], ebx
    mov dword [pt_used + ecx*4], 1
    mov eax, ecx
.out:
    pop edx
    pop ecx
    pop ebx
    popfd
    ret

task_exit:
    cli
    mov eax, [pt_cur]
    mov dword [pt_used + eax*4], 0
    sti
.wait:
    hlt
    jmp .wait

; give up the CPU now (safe with IF=0); all registers preserved
task_yield:
    pushfd
    push cs
    call pt_switch
    ret

; ZF=1 if the running task is the only one
task_alone:
    push eax
    push ecx
    xor eax, eax
    mov ecx, PT_MAX-1
.l: add eax, [pt_used + ecx*4]
    loop .l
    test eax, eax
    pop ecx
    pop eax
    ret

; program is exiting: drop every spawned task (caller is slot 0)
task_kill_children:
    pushad
    mov edi, pt_used + 4
    mov ecx, PT_MAX-1
    xor eax, eax
    cld
    rep stosd
    popad
    ret

; EBX = milliseconds; other tasks run while we wait
task_sleep_ms:
    pushad
    imul ebp, ebx, 1193         ; PIT units left
    call pit_read_counter
    mov esi, eax
.l: call task_yield
    sti                         ; let the timer in
    nop
    cli
    call pit_read_counter
    mov edx, esi
    sub edx, eax
    and edx, 0xFFFF
    mov esi, eax
    sub ebp, edx
    jg .l
    popad
    ret

irq_spurious:
    iretd

irq0_handler:
    pushad
    cld
    inc dword [pt_ticks]
    mov al, 0x20
    out 0x20, al
    jmp pt_pick
pt_switch:                      ; entry from task_yield (same stack frame)
    pushad
    cld
pt_pick:
    mov eax, [pt_cur]
    mov [pt_esp + eax*4], esp
.next:
    inc eax
    cmp eax, PT_MAX
    jb .chk
    xor eax, eax
.chk:
    cmp dword [pt_used + eax*4], 0
    je .next
    mov [pt_cur], eax
    mov esp, [pt_esp + eax*4]
    popad
    iretd

align 4
pt_cur    dd 0
pt_ticks  dd 0
pt_on     db 0
pt_mask1  db 0
pt_mask2  db 0
align 4
pt_used   times PT_MAX dd 0
pt_esp    times PT_MAX dd 0
align 16
pt_stacks times PT_MAX*PT_STACK db 0
