006db231 cmp byte ptr [esi + 0x308], 0
006db238 jne 0x6dbccb
006db23e mov eax, dword ptr [esi]
006db240 lea ecx, [ebp - 0x48]
006db243 push 0x1e
006db245 push ecx
006db246 push dword ptr [ebp + 0x14]
006db249 mov eax, dword ptr [eax + 0x20]
006db24c push dword ptr [ebp + 0x10]
006db24f push ecx
006db250 mov ecx, esi
006db252 movss dword ptr [esp], xmm0
006db257 call eax
006db259 test al, al
006db25b je 0x6dbccb
