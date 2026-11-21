006edca0 push ebp
006edca1 mov ebp, esp
006edca3 and esp, 0xfffffff8
006edca6 push esi
006edca7 mov esi, ecx
006edca9 push edi
006edcaa cmp dword ptr [esi + 0xc], 0
006edcae jne 0x6edd2d
006edcb0 mov eax, dword ptr [0xbfd65c]
006edcb5 mov ecx, 0x80
006edcba mov eax, dword ptr [eax + 0x18190]
006edcc0 mov eax, dword ptr [eax + 8]
006edcc3 cmp eax, 0xd
006edcc6 je 0x6edcce
006edcc8 cmp dword ptr [esi + 8], 0x64
006edccc jb 0x6edcd8
006edcce mov ecx, 0x10000080
006edcd3 cmp eax, 0xd
006edcd6 je 0x6edce8
006edcd8 cmp dword ptr [esi + 4], 8
006edcdc jne 0x6edce4
006edcde cmp dword ptr [esi + 8], 0x64
006edce2 jae 0x6edce8
006edce4 xor al, al
006edce6 jmp 0x6edcea
006edce8 mov al, 1
006edcea movss xmm1, dword ptr [0xb6a984]
006edcf2 movss xmm3, dword ptr [0xb6a940]
006edcfa movaps xmm2, xmm1
006edcfd push eax
006edcfe push 0
006edd00 push ecx
006edd01 push 2
006edd03 mov ecx, esi
006edd05 call 0x6dbd00
