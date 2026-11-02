#include "companion/component/behavior/Consumable/ConsumableRenderContext.h"

// The game reads Item::mUseAnim inline. These adapters replace two seven-byte
// instruction sequences, not function entries. preserve_all is verified with
// clang-cl's Win64 output; RAX is the result and R11 remains caller-saved.
// Explicit SEH prologues also allow native stack walking through the adapters.
extern "C" __attribute__((preserve_all)) unsigned companionConsumableAnimationValue(Item const* item) noexcept {
    return companion::ConsumableRenderContext::animation(item);
}

extern "C" void companionConsumableTestAnimation();
extern "C" void companionConsumableLoadAnimation();

// clang-format off
asm(R"(
.text
.def companionConsumableTestAnimation; .scl 2; .type 32; .endef
.globl companionConsumableTestAnimation
.p2align 4
.seh_proc companionConsumableTestAnimation
companionConsumableTestAnimation:
    push rax
    .seh_pushreg rax
    push rcx
    .seh_pushreg rcx
    push r11
    .seh_pushreg r11
    push rbp
    .seh_pushreg rbp
    sub rsp, 40
    .seh_stackalloc 40
    lea rbp, [rsp+32]
    .seh_setframe rbp, 32
    .seh_endprologue
    mov rcx, rax
    call companionConsumableAnimationValue
    xorps xmm7, xmm7
    cmp eax, 0
    lea rsp, [rbp+8]
    pop rbp
    pop r11
    pop rcx
    pop rax
    ret
.seh_endproc

.def companionConsumableLoadAnimation; .scl 2; .type 32; .endef
.globl companionConsumableLoadAnimation
.p2align 4
.seh_proc companionConsumableLoadAnimation
companionConsumableLoadAnimation:
    push rcx
    .seh_pushreg rcx
    push r11
    .seh_pushreg r11
    push rbp
    .seh_pushreg rbp
    sub rsp, 32
    .seh_stackalloc 32
    lea rbp, [rsp+32]
    .seh_setframe rbp, 32
    .seh_endprologue
    call companionConsumableAnimationValue
    mov esi, eax
    lea eax, [rsi-1]
    lea rsp, [rbp]
    pop rbp
    pop r11
    pop rcx
    ret
.seh_endproc
)");
// clang-format on
