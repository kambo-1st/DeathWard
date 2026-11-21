006b1ed3 mov al, byte ptr [ebx + 0xc]
006b1ed6 mov dword ptr [ebp - 4], esi
006b1ed9 test al, al
006b1edb movups xmm0, xmmword ptr [edi]
006b1ede lea esi, [ebp - 0x94]
006b1ee4 movzx eax, al
006b1ee7 cmovne esi, edi
006b1eea xor eax, 1
006b1eed mov edi, dword ptr [ebp - 0xa4]
006b1ef3 mov dword ptr [ebp - 0xe8], eax
