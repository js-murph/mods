.intel_syntax noprefix
.text
.global kitten_hook, chance_hook, special_hook, stray_hook, roll

# CatData::breed has already selected all seven values using Stimulation.
kitten_hook:
    lea rcx, [rdi + 0x6f0]
    lea rdx, [r12 + 0x6f0]
    lea r8, [r13 + 0x6f0]
    call breed
    mov r8, [r12 + 0x920]
    jmp 0x0a8fa8

# SpecialStrayChance is in xmm8 now. Reuse its expired stack slot, not a
# global or the no_breed flag (some special cats can breed).
chance_hook:
    mov byte ptr [rbp - 0x30], 0
    comisd xmm8, xmm7
    jmp 0x0aa4d3
special_hook:
    mov byte ptr [rbp - 0x30], 1
    movaps xmm12, xmm7
    xorps xmm0, xmm0
    jmp 0x0aa502
stray_hook:
    call 0x0b55b0  # original Appeal roll, with original stack arguments
    cmp byte ptr [rbp - 0x30], 0
    jne done
    lea rcx, [r12 + 0x6f0]
    call stray
done:
    jmp 0x0aacb8

# Use the same thread-local random stream as vanilla inheritance.
roll:
    mov rax, qword ptr gs:[0x58]
    mov edx, 0x178
    add rdx, [rax]
    jmp 0x1595a0
