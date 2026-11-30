#include "companion/component/behavior/ItemModel/ItemModelDroppedContext.h"

// Inline ItemActor::mItem address calculations cannot be intercepted as SDK
// methods. Return only a render view; the actor and its stored stack stay intact.
extern "C" __attribute__((preserve_all)) ItemStack const* companionDroppedItemView(ItemStack const* original) noexcept {
    return companion::ItemModelDroppedContext::select(original);
}

// The seven-byte instructions access ItemActor::mItem at 0x3D0. Load the
// projected stack into the original destination register and preserve flags
// and every other register, including the volatile arguments to native calls.
// clang-format off
asm(R"(
.text
.macro dropped_read name, actor, destination, offset=0, dereference=0
.def \name; .scl 2; .type 32; .endef
.globl \name
.p2align 4
.seh_proc \name
\name:
    pushfq
    .seh_stackalloc 8
    push rax
    .seh_pushreg rax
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
    lea rcx, [\actor+0x3d0]
    call companionDroppedItemView
    .if \dereference
    mov rax, [rax+\offset]
    .elseif \offset
    lea rax, [rax+\offset]
    .endif
    .ifc \destination,rcx
    mov [rbp+16], rax
    .else
    .ifc \destination,rax
    mov [rbp+24], rax
    .else
    mov \destination, rax
    .endif
    .endif
    lea rsp, [rbp]
    pop rbp
    pop r11
    pop rcx
    pop rax
    popfq
    ret
.seh_endproc
.endm

dropped_read companionDroppedStackRcx, rsi, rcx
dropped_read companionDroppedStackRdx, rsi, rdx
dropped_read companionDroppedStackR8, rsi, r8
dropped_read companionDroppedWeakItemRax, rsi, rax, 8, 1
dropped_read companionDroppedWeakItemRcx, rsi, rcx, 8, 1
dropped_read companionDroppedNbtAddress, rsi, rax, 0x18
dropped_read companionDroppedGroupStack, r8, rax
)");
// clang-format on
