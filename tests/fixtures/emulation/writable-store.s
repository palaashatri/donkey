	.intel_syntax noprefix
	.global _start
_start:
	mov	rax, 0x41
	mov	[data], rax
	mov	rax, [data]
	ret
	.org	0x100
data:
	.quad	0
