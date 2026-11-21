006ee2d9 mov ecx, dword ptr [ebp - 0x30]
006ee2dc xor eax, eax
006ee2de cmp dword ptr [ecx + 0xc], 4
006ee2e2 setl al
006ee2e5 lea eax, [eax*4 - 1]
006ee2ec mov dword ptr [ecx + 0x154], eax
