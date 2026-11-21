006ec150 mov edx, ebx
006ec152 cmp ebx, 1
006ec155 jg 0x6ebd85
006ec15b lea eax, [esi - 1]
006ec15e cmp eax, 4
006ec161 ja 0x6ec811
006ec167 jmp dword ptr [eax*4 + 0x6ed3c8]
006ec16e push 2
006ec170 lea ecx, [ebp - 0x60]
006ec173 call 0x7a7d50
006ec178 lea esi, [eax + 1]
006ec17b test esi, esi
006ec17d jle 0x6ec821
006ec183 push 0
006ec185 push 0
006ec187 push ecx
006ec188 mov ecx, dword ptr [0xbfd65c]
006ec18e lea eax, [ebp - 0x100]
006ec194 mov dword ptr [esp], 0x428c0000
006ec19b push edi
006ec19c push eax
006ec19d mov ecx, dword ptr [ecx + 0x18190]
006ec1a3 call 0x7cf240
006ec1a8 push ecx
006ec1a9 mov dword ptr [esp], 0xc1f00000
006ec1b0 push 0
006ec1b2 push dword ptr [ebp - 0xfc]
006ec1b8 push dword ptr [ebp - 0x100]
006ec1be push 0
006ec1c0 push edi
006ec1c1 call 0x6994f0
006ec1c6 add esp, 0x18
006ec1c9 sub esi, 1
006ec1cc jne 0x6ec183
006ec1ce mov esi, dword ptr [ebp - 0x54]
006ec1d1 mov edx, ebx
006ec1d3 mov ebx, dword ptr [ebp - 0x60]
006ec1d6 mov dword ptr [ebp - 0x48], esi
006ec1d9 mov dword ptr [ebp - 0x38], ebx
006ec1dc jmp 0x6ecfa2
