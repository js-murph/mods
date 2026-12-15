.intel_syntax noprefix
.text
# Build 25143593. Reuse the return-wear block, leaving charge resets before
# it and temporary flag cleanup after it in place.
    jmp return_cleanup

# Enter from cat finalization with its aligned stack and saved RBX/RSI/RDI.
# RDI = CatData, RCX = equipment. Run the displaced cleanup first.
recover:
    mov rbx, rcx
    call 0x0c9130
    cmp byte ptr [rdi + 0x7ac], 0
    je done
    test byte ptr [rdi + 0xbfa], 4  # OnCorpsePop: CatData.flags |= 0x40000
    jz done
    xor esi, esi
slot:
    cmp qword ptr [rbx], -1
    je next
    cmp qword ptr [rbx + 0x18], 0
    je next
    test byte ptr [rbx + 0x50], 0x29  # temporary, non-transferable or broken
    jnz next
    cmp dword ptr [rbx + 0x5c], 5
    jae next
    mov rcx, rbx
    call 0x2ddfe0  # quest item
    test al, al
    jnz next
    mov byte ptr [rbx + 0x5c], 3  # Worn (previous value is 0..4)
    mov rcx, rdi
    mov rdx, rbx
    push 1  # home storage, not the adventure backpack
    pop r8
    mov r9d, r8d
    call 0x0ca510  # same unequip-by-item helper used for surviving cats
next:
    add rbx, 0x60
    inc esi
    cmp esi, 5
    jne slot
done:
    jmp 0x0d2d6a
    .org 0x69, 0x90
return_cleanup:
