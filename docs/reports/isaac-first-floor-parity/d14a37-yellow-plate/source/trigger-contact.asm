008db4e0 mov eax, dword ptr [ebp - 0x20]
008db4e3 mov esi, dword ptr [eax + ebx*4]
008db4e6 cmp byte ptr [esi + 0x16b], 0
008db4ed jne 0x8db5c0
008db4f3 mov ecx, dword ptr [esi + 0x28]
008db4f6 cmp ecx, 1
008db4f9 jne 0x8db542
008db4fb cmp byte ptr [esi + 0x1f88], 0
008db502 jne 0x8db5c0
008db508 cmp byte ptr [esi + 0x16a], 0
008db50f je 0x8db559
008db511 mov eax, dword ptr [esi + 0x130c]
008db517 cmp eax, 0x1d
008db51a je 0x8db521
008db51c cmp eax, 0x26
008db51f jne 0x8db559
008db521 mov ecx, dword ptr [esi + 0x1d80]
008db527 test ecx, ecx
008db529 je 0x8db559
008db52b mov eax, dword ptr [ecx + 0x1550]
008db531 cmp eax, dword ptr [esi + 0x1550]
008db537 jge 0x8db559
008db539 cmp ecx, esi
008db53b je 0x8db559
008db53d jmp 0x8db5c0
008db542 lea eax, [ecx - 0xa]
008db545 cmp eax, 0x3dd
008db54a ja 0x8db5c0
008db54c cmp ecx, 0x36d
008db552 je 0x8db559
008db554 cmp ecx, 0x35
008db557 jne 0x8db5c0
008db559 mov eax, dword ptr [0xbfd65c]
008db55e movss xmm4, dword ptr [0xb6aa3c]
008db566 movss xmm2, dword ptr [esi + 0x294]
008db56e movss xmm1, dword ptr [esi + 0x298]
008db576 mov ecx, dword ptr [eax + 0x18190]
008db57c mov eax, dword ptr [edi + 0x24]
008db57f cdq
008db580 idiv dword ptr [ecx + 0xc]
008db583 cmp dword ptr [edi + 0xc], 0
008db587 movd xmm0, edx
008db58b cvtdq2ps xmm0, xmm0
008db58e mulss xmm0, xmm4
008db592 addss xmm0, xmm4
008db596 subss xmm2, xmm0
008db59a movd xmm0, eax
008db59e cvtdq2ps xmm0, xmm0
008db5a1 mulss xmm0, xmm4
008db5a5 addss xmm0, xmm5
008db5a9 subss xmm1, xmm0
008db5ad jne 0x8db5c0
008db5af mulss xmm1, xmm1
008db5b3 mulss xmm2, xmm2
008db5b7 addss xmm1, xmm2
008db5bb comiss xmm3, xmm1
008db5be ja 0x8db5cf
008db5c0 inc ebx
008db5c1 cmp ebx, dword ptr [ebp - 0x18]
008db5c4 jb 0x8db4e0
008db5ca jmp 0x8db6d8
