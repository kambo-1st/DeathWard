006ee623 lea eax, [esp + 0x40]
006ee627 mov ecx, ebx
006ee629 push eax
006ee62a call 0x6dae90
006ee62f movss xmm2, dword ptr [0xb6a614]
006ee637 mov ecx, dword ptr [0xbfd65c]
006ee63d push eax
006ee63e call 0x6d5600
006ee643 movups xmm0, xmmword ptr [0xbfec58]
006ee64a push 0
006ee64c push 0
006ee64e push 0x1004
006ee653 sub esp, 0x10
006ee656 mov ecx, ebx
006ee658 mov eax, esp
006ee65a push 0
006ee65c push 0
006ee65e sub esp, 8
006ee661 movups xmmword ptr [eax], xmm0
006ee664 lea eax, [esp + 0x6c]
006ee668 mov dword ptr [esp + 4], 0x42960000
006ee670 mov dword ptr [esp], 0x42c80000
006ee677 push eax
006ee678 call 0x6dae90
006ee67d mov ecx, dword ptr [0xbfd65c]
006ee683 push eax
006ee684 call 0x6d1750
006ee689 lea eax, [esp + 0x40]
006ee68d mov ecx, ebx
006ee68f push eax
006ee690 call 0x6dae90
006ee695 mov ecx, eax
006ee697 call 0x6ee860
006ee69c push ecx
006ee69d push dword ptr [ebx + 0x14]
006ee6a0 lea eax, [esp + 0x48]
006ee6a4 mov ecx, ebx
006ee6a6 push eax
006ee6a7 call 0x6dae90
006ee6ac mov ecx, eax
006ee6ae call 0x6ee920
006ee6b3 mov ecx, dword ptr [ebx + 0x24]
006ee6b6 add esp, 8
006ee6b9 cmp ecx, 0x1bf
006ee6bf ja 0x6ee6f6
006ee6c1 mov eax, dword ptr [0xbfd65c]
006ee6c6 mov eax, dword ptr [eax + 0x18190]
006ee6cc mov dword ptr [eax + ecx*4 + 0x76c], 0x384
