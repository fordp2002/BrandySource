# upper-amd64.s - for CALL: changes a string to capitals, as in CALL code%,a$
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
# Licence: GPL-3.0
#
# R11 has the address of the parameter list. Its first word is the address of the string's information
# block: the string's address, then its length in a byte.

	.intel_syntax noprefix
	mov	eax, [r11]
	mov	edx, [rax]		# The string
	movzx	ecx, byte ptr [rax + 4]	# Its length
again:
	sub	ecx, 1
	js	done
	mov	bl, [rdx]
	inc	edx
	cmp	bl, 'a'
	jb	again
	cmp	bl, 'z'
	ja	again
	and	byte ptr [rdx - 1], 0xDF
	jmp	again
done:
	test	eax, eax		# Clears overflow: there is no error
	ret
