#include "companion/component/behavior/ItemModel/ItemModelDroppedContext.h"

// Inline ItemActor::mItem address calculations cannot be intercepted as SDK
// methods. Return only a render view; the actor and its stored stack stay intact.
extern "C" __attribute__((preserve_all)) ItemStack const* companionDroppedItemView(ItemStack const* original) noexcept {
    return companion::ItemModelDroppedContext::select(original);
}

// Client26.51.1: render uses RSI=ItemActor and R14=stack; _renderItemGroup
// uses R8=ItemActor and RAX=stack. Both replaced LEAs are seven bytes. Their
// flags are dead before the next call/arithmetic instruction. preserve_all
// saves the remaining GPR/SIMD state; R11 and argument RCX are saved here.
// clang-format off
asm(R"(
.text
.def companionDroppedRenderStack; .scl 2; .type 32; .endef
.globl companionDroppedRenderStack
.p2align 4
.seh_proc companionDroppedRenderStack
companionDroppedRenderStack:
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
    lea rcx, [rsi+0x3b0]
    call companionDroppedItemView
    mov r14, rax
    lea rsp, [rbp+8]
    pop rbp
    pop r11
    pop rcx
    pop rax
    ret
.seh_endproc

.def companionDroppedGroupStack; .scl 2; .type 32; .endef
.globl companionDroppedGroupStack
.p2align 4
.seh_proc companionDroppedGroupStack
companionDroppedGroupStack:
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
    lea rcx, [r8+0x3b0]
    call companionDroppedItemView
    lea rsp, [rbp]
    pop rbp
    pop r11
    pop rcx
    ret
.seh_endproc
)");
// clang-format on
