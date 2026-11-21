006ebd50 mov ebx, dword ptr [ebp - 0x40]
006ebd53 mov ecx, 5
006ebd58 cmp ebx, 1
006ebd5b mov eax, 0xa
006ebd60 cmovg eax, ecx
006ebd63 lea ecx, [ebp - 0x60]
006ebd66 push eax
006ebd67 call 0x7a7d50
006ebd6c sub eax, 1
006ebd6f je 0x6ec150
006ebd75 sub eax, 1
006ebd78 je 0x6ebd96
006ebd7a sub eax, 1
006ebd7d je 0x6ec150
006ebd83 mov edx, ebx
006ebd85 mov esi, dword ptr [ebp - 0x54]
006ebd88 mov ebx, dword ptr [ebp - 0x60]
006ebd8b mov dword ptr [ebp - 0x48], esi
006ebd8e mov dword ptr [ebp - 0x38], ebx
006ebd91 jmp 0x6ecfa2
006ebd96 mov eax, esi
006ebd98 sub eax, 2
006ebd9b je 0x6ec0ab
006ebda1 sub eax, 1
006ebda4 je 0x6ec003
006ebdaa sub eax, 1
006ebdad je 0x6ebf1c
006ebdb3 push 2
006ebdb5 lea ecx, [ebp - 0x60]
006ebdb8 call 0x7a7d50
006ebdbd mov edx, ebx
006ebdbf lea esi, [eax + 1]
006ebdc2 test esi, esi
006ebdc4 jle 0x6ebd85
