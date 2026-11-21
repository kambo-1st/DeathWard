007b10e0 mov esi, dword ptr [ebp - 0x504]
007b10e6 mov edi, dword ptr [ebp - 0x51c]
007b10ec lea eax, [esi + 0x14]
007b10ef mov byte ptr [edi + 0x11f5], 1
007b10f6 cmp dword ptr [eax + 0x14], 0x10
007b10fa jb 0x7b10fe
007b10fc mov eax, dword ptr [eax]
007b10fe push eax
007b10ff push dword ptr [esi + 0xc]
007b1102 push dword ptr [esi + 8]
007b1105 push 0xb4dca0
007b110a push 0
007b110c call 0x95e330
007b1111 mov ecx, dword ptr [0xbfd65c]
007b1117 add esp, 0x14
007b111a lea ecx, [ecx + 0x1a5cc]
007b1120 call 0x704a50
007b1125 mov ecx, edi
007b1127 call 0x7a9d70
007b112c movzx eax, byte ptr [esi + 0x46]
007b1130 add eax, 2
007b1133 mov dword ptr [edi + 0xc], eax
007b1136 movzx eax, byte ptr [esi + 0x47]
007b113a add eax, 2
007b113d cmp byte ptr [edi + 0x6e3d], 0
007b1144 mov dword ptr [edi + 0x10], eax
007b1147 jne 0x7b136c
