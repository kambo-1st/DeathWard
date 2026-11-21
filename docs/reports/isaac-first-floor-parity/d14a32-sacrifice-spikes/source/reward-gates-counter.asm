006db30f cmp dword ptr [ebx + 4], 8
006db313 jne 0x6dbccb
006db319 mov eax, dword ptr [esi + 0x28]
006db31c cmp eax, 1
006db31f je 0x6db334
006db321 cmp eax, 3
006db324 jne 0x6dbccb
006db32a cmp dword ptr [esi + 0x2c], 0x3e
006db32e jne 0x6dbccb
006db334 or edi, 0
006db337 je 0x6dbccb
006db33d mov eax, dword ptr [0xbfd65c]
006db342 mov eax, dword ptr [eax + 0x18190]
006db348 cmp dword ptr [eax + 8], 0xd
006db34c je 0x6db358
006db34e cmp dword ptr [ebx + 8], 0x64
006db352 jb 0x6dbccb
006db358 mov eax, dword ptr [eax + 4]
006db35b mov eax, dword ptr [eax + 0x44]
006db35e shr eax, 2
006db361 test al, 1
006db363 jne 0x6dbccb
006db369 mov ecx, esi
006db36b call 0x681340
006db370 mov esi, eax
006db372 test esi, esi
006db374 je 0x6db393
006db376 cmp dword ptr [esi + 0x28], 1
006db37a jne 0x6db393
006db37c cmp dword ptr [esi + 0x130c], 0x28
006db383 jne 0x6db38f
006db385 mov edi, dword ptr [esi + 0x1d80]
006db38b test edi, edi
006db38d jne 0x6db397
006db38f mov edi, esi
006db391 jmp 0x6db397
006db393 xor esi, esi
006db395 xor edi, edi
006db397 lea ecx, [ebx + 0x2c]
006db39a call 0x7a7e20
006db39f mov ecx, dword ptr [ebx + 0x18]
006db3a2 movq xmm0, qword ptr [0xa08ab8]
006db3aa mov dword ptr [ebp - 0x20], eax
006db3ad mov eax, dword ptr [0xa08ac0]
006db3b2 mov dword ptr [ebp - 0x14], eax
006db3b5 lea eax, [ecx + 1]
006db3b8 mov dword ptr [ebx + 0x18], eax
006db3bb cmp dword ptr [ebx + 8], 0x64
006db3bf movq qword ptr [ebp - 0x1c], xmm0
