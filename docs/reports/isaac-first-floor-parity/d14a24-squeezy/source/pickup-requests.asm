0072bbda cmp byte ptr [ebp + 0x10], 0
0072bbde je 0x72e057
0072bbe4 mov dword ptr [ebp - 0x30], 0
0072bbeb lea eax, [esi + 0x294]
0072bbf1 push 0
0072bbf3 push 0
0072bbf5 push ecx
0072bbf6 mov ecx, dword ptr [0xbfd65c]
0072bbfc mov dword ptr [esp], 0x42200000
0072bc03 push eax
0072bc04 lea eax, [ebp - 0x40]
0072bc07 mov ecx, dword ptr [ecx + 0x18190]
0072bc0d push eax
0072bc0e call 0x7cf240
0072bc13 mov edx, dword ptr [edi]
0072bc15 test edx, edx
0072bc17 jne 0x72bc2f
0072bc19 push 0xb4d6c4
0072bc1e push 3
0072bc20 call 0x95e330
0072bc25 mov edx, dword ptr [edi]
0072bc27 add esp, 8
0072bc2a test edx, edx
0072bc2c jne 0x72bc2f
0072bc2e int3
0072bc2f mov ecx, dword ptr [edi + 4]
0072bc32 mov eax, edx
0072bc34 shr eax, cl
0072bc36 mov ecx, dword ptr [edi + 8]
0072bc39 xor eax, edx
0072bc3b mov edx, eax
0072bc3d shl edx, cl
0072bc3f mov ecx, dword ptr [edi + 0xc]
0072bc42 xor edx, eax
0072bc44 mov eax, edx
0072bc46 shr eax, cl
0072bc48 mov ecx, dword ptr [0xbfd65c]
0072bc4e xor eax, edx
0072bc50 push eax
0072bc51 push 3
0072bc53 push esi
0072bc54 push 0xc02fec
0072bc59 mov dword ptr [edi], eax
0072bc5b lea eax, [ebp - 0x40]
0072bc5e push eax
0072bc5f push 0xa
0072bc61 push 5
0072bc63 call 0x422e20
0072bc68 mov ecx, dword ptr [ebp - 0x30]
0072bc6b mov dword ptr [eax + 0x4a0], ecx
0072bc71 inc ecx
0072bc72 mov dword ptr [ebp - 0x30], ecx
0072bc75 lea eax, [esi + 0x294]
0072bc7b cmp ecx, 2
0072bc7e jl 0x72bbf1
0072bc84 jmp 0x72e057
