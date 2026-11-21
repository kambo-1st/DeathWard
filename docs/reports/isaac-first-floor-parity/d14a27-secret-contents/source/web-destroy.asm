006f0650 cmp dword ptr [ecx + 0xc], 0
006f0654 jne 0x6f0696
006f0656 push esi
006f0657 lea esi, [ecx + 0x40]
006f065a mov dword ptr [ecx + 0xc], 1
006f0661 push 1
006f0663 push 0xb42f20
006f0668 mov ecx, esi
006f066a call 0x405740
006f066f test al, al
006f0671 je 0x6f0690
006f0673 mov eax, dword ptr [esi + 0x34]
006f0676 test eax, eax
006f0678 je 0x6f0690
006f067a lea ecx, [esi + 0x30]
006f067d xorps xmm1, xmm1
006f0680 call 0x403c00
006f0685 mov eax, dword ptr [esi + 0x34]
006f0688 test eax, eax
006f068a je 0x6f0690
006f068c mov byte ptr [esi + 0x44], 0
006f0690 mov al, 1
006f0692 pop esi
006f0693 ret 4
006f0696 xor al, al
