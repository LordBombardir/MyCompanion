#include "companion/component/behavior/InteractAnimation/InteractRenderContext.h"

extern "C" __attribute__((preserve_all)) void companionInteractSelectSwing(float* value) noexcept {
    if (companion::InteractRenderContext::suppressLegacySwing()) *value = 0.0f;
}

// Called at an instruction boundary, with the game's stack aligned to 16 bytes
// before CALL. Keep the original scalar operations and XMM7's upper lanes. The
// helper can change only the scalar result; every other register/flag survives.
// clang-format off
asm(R"(
.text
.def companionInteractSwing; .scl 2; .type 32; .endef
.globl companionInteractSwing
.p2align 4
.seh_proc companionInteractSwing
companionInteractSwing:
    mulss xmm7, xmm6
    addss xmm7, xmm1
    pushfq
    .seh_stackalloc 8
    push rcx
    .seh_pushreg rcx
    push r11
    .seh_pushreg r11
    push rbp
    .seh_pushreg rbp
    sub rsp, 72
    .seh_stackalloc 72
    lea rbp, [rsp+64]
    .seh_setframe rbp, 64
    movaps [rsp+32], xmm7
    .seh_savexmm xmm7, 32
    .seh_endprologue
    lea rcx, [rsp+32]
    call companionInteractSelectSwing
    movaps xmm7, [rsp+32]
    lea rsp, [rbp+8]
    pop rbp
    pop r11
    pop rcx
    popfq
    ret
.seh_endproc
)");
// clang-format on
