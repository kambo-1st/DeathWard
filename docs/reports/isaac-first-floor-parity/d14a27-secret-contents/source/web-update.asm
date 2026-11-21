006f03e0 push ebp
006f03e1 mov ebp, esp
006f03e3 and esp, 0xfffffff8
006f03e6 sub esp, 0x30
006f03e9 cmp dword ptr [ecx + 0xc], 0
006f03ed push esi
006f03ee push edi
006f03ef mov dword ptr [esp + 8], ecx
006f03f3 jne 0x6f0621
006f03f9 mov esi, dword ptr [0xbfd65c]
006f03ff mov eax, dword ptr [esi + 0x1a30dc]
006f0405 and eax, 0x80000003
006f040a jns 0x6f0413
006f040c dec eax
006f040d or eax, 0xfffffffc
006f0410 add eax, 1
006f0413 jne 0x6f0621
006f0419 mov eax, dword ptr [esi + 0x1ba54]
006f041f xor edi, edi
006f0421 sub eax, dword ptr [esi + 0x1ba50]
006f0427 sar eax, 2
006f042a test eax, eax
006f042c je 0x6f0621
006f0432 movss xmm4, dword ptr [0xb6c980]
006f043a movss xmm3, dword ptr [0xb6aa3c]
006f0442 mov ecx, dword ptr [esi + 0x1ba54]
006f0448 lea edx, [esi + 0x1ba50]
006f044e mov eax, ecx
006f0450 mov dword ptr [esp + 0xc], edx
006f0454 sub eax, dword ptr [edx]
006f0456 test eax, 0xfffffffc
006f045b jne 0x6f0489
006f045d push 0xb3f4d0
006f0462 push 3
006f0464 call 0x95e330
006f0469 mov edx, dword ptr [esp + 0x14]
006f046d add esp, 8
006f0470 mov esi, dword ptr [0xbfd65c]
006f0476 movss xmm3, dword ptr [0xb6aa3c]
006f047e movss xmm4, dword ptr [0xb6c980]
006f0486 mov ecx, dword ptr [edx + 4]
006f0489 mov eax, dword ptr [edx]
006f048b sub ecx, eax
006f048d sar ecx, 2
006f0490 cmp edi, ecx
006f0492 jae 0x6f0497
006f0494 lea eax, [eax + edi*4]
006f0497 mov ecx, dword ptr [eax]
006f0499 mov dword ptr [esp + 0xc], ecx
006f049d mov eax, dword ptr [ecx + 0x17c]
006f04a3 test eax, eax
006f04a5 je 0x6f05f5
006f04ab cmp eax, 3
006f04ae je 0x6f05f5
006f04b4 cmp eax, 1
006f04b7 je 0x6f05f5
006f04bd cmp eax, 2
006f04c0 je 0x6f05f5
006f04c6 movss xmm1, dword ptr [ecx + 0x294]
006f04ce xorps xmm0, xmm0
006f04d1 movss xmm2, dword ptr [ecx + 0x298]
006f04d9 mov eax, dword ptr [esp + 8]
006f04dd mov ecx, dword ptr [esi + 0x18190]
006f04e3 mov eax, dword ptr [eax + 0x24]
006f04e6 mov ecx, dword ptr [ecx + 0xc]
006f04e9 cdq
006f04ea idiv ecx
006f04ec cvtsi2ss xmm0, eax
006f04f0 mulss xmm0, xmm3
006f04f4 addss xmm0, dword ptr [0xb6ab20]
006f04fc subss xmm2, xmm0
006f0500 xorps xmm0, xmm0
006f0503 cvtsi2ss xmm0, edx
006f0507 andps xmm2, xmm4
006f050a mulss xmm0, xmm3
006f050e addss xmm0, xmm3
006f0512 subss xmm1, xmm0
006f0516 movss xmm0, dword ptr [0xb6a9cc]
006f051e andps xmm1, xmm4
006f0521 maxss xmm2, xmm1
006f0525 comiss xmm0, xmm2
006f0528 jbe 0x6f05f5
006f052e sub esp, 0x2c
006f0531 mov dword ptr [esp + 0x3c], 0
006f0539 mov eax, esp
006f053b mov dword ptr [esp + 0x40], 0
006f0543 mov dword ptr [esp + 0x44], 0
006f054b mov dword ptr [esp + 0x48], 0
006f0553 push ecx
006f0554 mov ecx, dword ptr [esp + 0x3c]
006f0558 mov dword ptr [eax + 0x10], 0
006f055f mov dword ptr [eax + 0x14], 0
006f0566 mov dword ptr [eax + 0x18], 0
006f056d mov dword ptr [eax + 0x1c], 0
006f0574 mov dword ptr [eax], 0x3f800000
006f057a mov dword ptr [eax + 4], 0x3f800000
006f0581 mov dword ptr [eax + 8], 0x3fa66666
006f0588 mov dword ptr [eax + 0xc], 0x3f800000
006f058f mov dword ptr [eax + 0x20], 0x3e20a0a1
006f0596 mov dword ptr [eax + 0x24], 0x3e20a0a1
006f059d mov dword ptr [eax + 0x28], 0x3e20a0a1
006f05a4 lea eax, [esp + 0x40]
006f05a8 movss xmm1, dword ptr [0xc02fec]
006f05b0 movss xmm0, dword ptr [0xc02ff0]
006f05b8 mov dword ptr [esp], 0x3f400000
006f05bf push 4
006f05c1 push eax
006f05c2 movss dword ptr [esp + 0x58], xmm1
006f05c8 movss dword ptr [esp + 0x5c], xmm0
006f05ce movss dword ptr [esp + 0x60], xmm1
006f05d4 movss dword ptr [esp + 0x64], xmm0
006f05da mov dword ptr [esp + 0x68], 0
006f05e2 mov dword ptr [esp + 0x6c], 0
006f05ea call 0x685400
006f05ef mov esi, dword ptr [0xbfd65c]
006f05f5 mov eax, dword ptr [esi + 0x1ba54]
006f05fb inc edi
006f05fc sub eax, dword ptr [esi + 0x1ba50]
006f0602 movss xmm3, dword ptr [0xb6aa3c]
006f060a movss xmm4, dword ptr [0xb6c980]
006f0612 sar eax, 2
006f0615 cmp edi, eax
006f0617 jb 0x6f0442
006f061d mov ecx, dword ptr [esp + 8]
006f0621 cmp byte ptr [ecx + 0x149], 0
006f0628 je 0x6f0641
006f062a add ecx, 0x70
006f062d call 0x403d60
006f0632 mov ecx, dword ptr [esp + 8]
006f0636 lea ecx, [ecx + 0x90]
006f063c call 0x403d60
006f0641 pop edi
006f0642 pop esi
006f0643 mov esp, ebp
006f0645 pop ebp
006f0646 ret
