# asm-json/json.inc — Minimal pure x86_64 GAS JSON & NDJSON scanner for asmr-index
# Namespace prefix: asm_json_

.ifndef ASM_JSON_INC
.equ ASM_JSON_INC, 1

# Find `"key": "value"` in a JSON object slice [rdi .. rdi+rsi)
# rdi = const char *json
# rsi = size_t json_len
# rdx = const char *key (NUL-terminated)
# rcx = char *out_buf
# r8  = size_t out_cap
# -> rax = 1 if found else 0
.section .text.asm_json_get_str,"axG",@progbits,asm_json_get_str,comdat
.globl asm_json_get_str
asm_json_get_str:
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    movq  %rdi, %r12         # cur
    leaq  (%rdi,%rsi,1), %r13 # end
    movq  %rdx, %r14         # key
    movq  %rcx, %r15         # out_buf
    movq  %r8,  %rbx         # out_cap

1:
    cmpq  %r13, %r12
    jge   .Ljson_nf
    cmpb  $'"', (%r12)
    jne   19f
    incq  %r12
    # Match key
    movq  %r12, %rdi
    movq  %r14, %rsi
2:
    movzbl (%rsi), %ecx
    testl  %ecx, %ecx
    jz     21f
    cmpq   %r13, %rdi
    jge    .Ljson_nf
    movzbl (%rdi), %eax
    cmpl   %ecx, %eax
    jne    19f
    incq   %rdi
    incq   %rsi
    jmp    2b
21:
    cmpq   %r13, %rdi
    jge    .Ljson_nf
    cmpb   $'"', (%rdi)
    jne    19f
    incq   %rdi
    # Skip whitespace before ':'
22:
    cmpq   %r13, %rdi
    jge    .Ljson_nf
    movzbl (%rdi), %eax
    cmpl   $' ', %eax
    je     221f
    cmpl   $'\t', %eax
    je     221f
    cmpl   $'\n', %eax
    je     221f
    cmpl   $'\r', %eax
    je     221f
    jmp    23f
221:
    incq   %rdi
    jmp    22b
23:
    cmpl   $':', %eax
    jne    19f
    incq   %rdi
    # Skip whitespace after ':'
24:
    cmpq   %r13, %rdi
    jge    .Ljson_nf
    movzbl (%rdi), %eax
    cmpl   $' ', %eax
    je     241f
    cmpl   $'\t', %eax
    je     241f
    cmpl   $'\n', %eax
    je     241f
    cmpl   $'\r', %eax
    je     241f
    jmp    25f
241:
    incq   %rdi
    jmp    24b
25:
    cmpl   $'"', %eax
    jne    19f
    incq   %rdi
    xorq   %rcx, %rcx
    leaq   -1(%rbx), %rdx
26:
    cmpq   %r13, %rdi
    jge    27f
    movzbl (%rdi), %eax
    cmpl   $'"', %eax
    je     27f
    cmpl   $'\\', %eax
    jne    261f
    incq   %rdi
    cmpq   %r13, %rdi
    jge    27f
    movzbl (%rdi), %eax
261:
    cmpq   %rdx, %rcx
    jge    262f
    movb   %al, (%r15,%rcx,1)
    incq   %rcx
262:
    incq   %rdi
    jmp    26b
27:
    movb   $0, (%r15,%rcx,1)
    movl   $1, %eax
    jmp    .Ljson_done

19:
    incq   %r12
    jmp    1b

.Ljson_nf:
    xorl   %eax, %eax
.Ljson_done:
    popq   %r15
    popq   %r14
    popq   %r13
    popq   %r12
    popq   %rbx
    ret

# Return the last non-empty NDJSON line (for sparse index shards)
# rdi = const char *ndjson, rsi = size_t len, rdx = size_t *out_len
# -> rax = ptr to start of last non-empty line (or 0 if empty)
.section .text.asm_json_last_line,"axG",@progbits,asm_json_last_line,comdat
.globl asm_json_last_line
asm_json_last_line:
    movq  %rsi, %rcx
    # Trim trailing whitespace/newlines
1:
    testq %rcx, %rcx
    jz    3f
    movzbl -1(%rdi,%rcx,1), %eax
    cmpl  $'\n', %eax
    je    11f
    cmpl  $'\r', %eax
    je    11f
    cmpl  $' ', %eax
    je    11f
    cmpl  $'\t', %eax
    je    11f
    jmp   2f
11:
    decq  %rcx
    jmp   1b
2:
    # rcx = end offset of last line; scan backwards to previous '\n' or 0
    movq  %rcx, %r8
21:
    testq %r8, %r8
    jz    22f
    cmpb  $'\n', -1(%rdi,%r8,1)
    je    22f
    decq  %r8
    jmp   21b
22:
    leaq  (%rdi,%r8,1), %rax
    subq  %r8, %rcx
    movq  %rcx, (%rdx)
    ret
3:
    xorq  %rax, %rax
    movq  $0, (%rdx)
    ret

.text
.endif
