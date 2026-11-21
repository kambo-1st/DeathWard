006ee310 push ebp
006ee311 mov ebp, esp
006ee313 and esp, 0xfffffff8
006ee316 sub esp, 0x3c
006ee319 push ebx
006ee31a mov ebx, ecx
006ee31c xor edx, edx
006ee31e mov eax, 2
006ee323 mov dword ptr [esp + 0x2c], ebx
006ee327 push esi
006ee328 push edi
006ee329 mov ecx, dword ptr [ebx + 0xc]
006ee32c cmp ecx, 4
006ee32f cmovge eax, edx
006ee332 mov dword ptr [ebx + 0x3c], eax
006ee335 ja 0x6ee6f6
006ee33b jmp dword ptr [ecx*4 + 0x6ee700]
006ee342 push 0
006ee344 push 0xb3fd8c
006ee349 lea ecx, [ebx + 0x40]
006ee34c call 0x4054f0
006ee351 pop edi
006ee352 pop esi
006ee353 pop ebx
006ee354 mov esp, ebp
006ee356 pop ebp
006ee357 ret
006ee358 push 0
006ee35a push 0xb49290
006ee35f lea ecx, [ebx + 0x40]
006ee362 call 0x4054f0
006ee367 pop edi
006ee368 pop esi
006ee369 pop ebx
006ee36a mov esp, ebp
006ee36c pop ebp
006ee36d ret
006ee36e push 0xb492ac
006ee373 lea ecx, [ebx + 0x40]
006ee376 call 0x405640
006ee37b test al, al
006ee37d jne 0x6ee6de
006ee383 dec dword ptr [ebx + 0x154]
006ee389 cmp dword ptr [ebx + 0x154], 0
006ee390 jg 0x6ee6e7
006ee396 push 0
006ee398 push 0xb492ac
006ee39d lea ecx, [ebx + 0x40]
006ee3a0 call 0x4054f0
006ee3a5 cmp dword ptr [ebx + 0x154], 0
006ee3ac jne 0x6ee6f6
