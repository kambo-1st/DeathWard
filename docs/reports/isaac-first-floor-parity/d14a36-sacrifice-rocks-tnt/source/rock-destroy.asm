006e93e0 push ebp
006e93e1 mov ebp, esp
006e93e3 sub esp, 0x40
006e93e6 mov eax, dword ptr [0xbaa3b4]
006e93eb xor eax, ebp
006e93ed mov dword ptr [ebp - 4], eax
006e93f0 push ebx
006e93f1 mov ebx, dword ptr [0xbfd65c]
006e93f7 push esi
006e93f8 push edi
006e93f9 mov edi, ecx
006e93fb movss xmm1, dword ptr [0xb6aa3c]
006e9403 mov eax, dword ptr [ebx + 0x18190]
006e9409 mov ecx, dword ptr [eax + 0xc]
006e940c mov eax, dword ptr [edi + 0x24]
006e940f cdq
006e9410 idiv ecx
006e9412 mov eax, dword ptr [edi + 0x24]
006e9415 movd xmm0, edx
006e9419 cdq
006e941a idiv ecx
006e941c cmp dword ptr [edi + 0xc], 1
006e9420 cvtdq2ps xmm0, xmm0
006e9423 mulss xmm0, xmm1
006e9427 addss xmm0, xmm1
006e942b movss dword ptr [ebp - 0x38], xmm0
006e9430 movd xmm0, eax
006e9434 cvtdq2ps xmm0, xmm0
006e9437 mulss xmm0, xmm1
006e943b addss xmm0, dword ptr [0xb6ab20]
006e9443 movss dword ptr [ebp - 0x34], xmm0
006e9448 jne 0x6e945f
006e944a mov ecx, dword ptr [edi + 4]
006e944d call 0x6eac10
006e9452 mov ecx, edi
006e9454 call 0x6eac60
006e9459 mov ebx, dword ptr [0xbfd65c]
006e945f mov ecx, dword ptr [edi + 4]
006e9462 cmp ecx, 5
006e9465 jne 0x6e955a
006e946b cmp byte ptr [ebp + 8], 0
006e946f jne 0x6e9591
006e9475 mov eax, dword ptr [edi + 0xc]
006e9478 cmp eax, 2
006e947b je 0x6e953c
006e9481 cmp eax, 1
006e9484 je 0x6e9551
006e948a cmp dword ptr [edi + 0x190], 0
006e9491 jg 0x6e9551
006e9497 cmp eax, 3
006e949a jne 0x6e953c
006e94a0 mov ecx, dword ptr [edi + 0x24]
006e94a3 mov dword ptr [edi + 0xc], 2
006e94aa mov dword ptr [edi + 0x3c], 0
006e94b1 cmp ecx, 0x1bf
006e94b7 ja 0x6e94ca
006e94b9 mov eax, dword ptr [ebx + 0x18190]
006e94bf mov dword ptr [eax + ecx*4 + 0x76c], 0x384
006e94ca movups xmm0, xmmword ptr [0xbfec58]
006e94d1 push 0
006e94d3 push 0
006e94d5 push 4
006e94d7 sub esp, 0x10
006e94da mov ecx, ebx
006e94dc mov eax, esp
006e94de push 0
006e94e0 push 1
006e94e2 sub esp, 8
006e94e5 movups xmmword ptr [eax], xmm0
006e94e8 lea eax, [ebp - 0x38]
006e94eb mov dword ptr [esp + 4], 0x42780000
006e94f3 mov dword ptr [esp], 0x42200000
006e94fa push eax
006e94fb call 0x6d1750
006e9500 movss xmm2, dword ptr [0xb6a614]
006e9508 lea eax, [ebp - 0x38]
006e950b mov ecx, dword ptr [0xbfd65c]
006e9511 push eax
006e9512 call 0x6d5600
006e9517 call 0x6c3d90
006e951c mov ecx, dword ptr [0xbfd65c]
006e9522 push eax
006e9523 push 0
006e9525 push 0
006e9527 push 0xc02fec
006e952c lea eax, [ebp - 0x38]
006e952f push eax
006e9530 push 1
006e9532 push 0x3e8
006e9537 call 0x422e20
006e953c xor al, al
006e953e pop edi
006e953f pop esi
006e9540 pop ebx
006e9541 mov ecx, dword ptr [ebp - 4]
006e9544 xor ecx, ebp
006e9546 call 0x9eacd7
006e954b mov esp, ebp
006e954d pop ebp
006e954e ret 4
006e9551 mov dword ptr [edi + 0xc], 3
006e9558 jmp 0x6e953c
006e955a cmp ecx, 0x16
006e955d jne 0x6e9587
006e955f cmp dword ptr [edi + 0xc], 1
006e9563 jne 0x6e9591
006e9565 push 9
006e9567 push 0xb4ab10
006e956c lea ecx, [edi + 0x154]
006e9572 mov dword ptr [edi + 0xc], 4
006e9579 call 0x407c80
006e957e mov ecx, edi
006e9580 call 0x6ea790
006e9585 jmp 0x6e953c
006e9587 cmp ecx, 3
006e958a je 0x6e953c
006e958c cmp ecx, 0x18
006e958f je 0x6e953c
006e9591 mov eax, dword ptr [edi + 0xc]
006e9594 cmp eax, 1
006e9597 je 0x6e959e
006e9599 cmp eax, 4
006e959c jne 0x6e953c
006e959e xor edx, edx
006e95a0 call 0x6eae00
006e95a5 mov ecx, dword ptr [edi + 0x24]
006e95a8 mov esi, dword ptr [0xbfd65c]
006e95ae mov dword ptr [edi + 0xc], 2
006e95b5 mov dword ptr [edi + 0x3c], 0
006e95bc cmp ecx, 0x1bf
006e95c2 ja 0x6e95d5
006e95c4 mov eax, dword ptr [esi + 0x18190]
006e95ca mov dword ptr [eax + ecx*4 + 0x76c], 0x384
006e95d5 call 0x6c3d90
006e95da push 0
006e95dc push ecx
006e95dd mov edx, eax
006e95df mov dword ptr [esp], 0x47c35000
006e95e6 lea ecx, [ebp - 0x30]
006e95e9 and edx, 1
006e95ec call 0x402120
006e95f1 push eax
006e95f2 push ecx
006e95f3 mov dword ptr [esp], 0x40a00000
006e95fa lea eax, [edx + 2]
006e95fd push eax
006e95fe push 4
006e9600 lea eax, [ebp - 0x38]
006e9603 mov ecx, esi
006e9605 push eax
006e9606 call 0x6d57a0
006e960b mov ecx, edi
006e960d call 0x6ea7f0
006e9612 mov eax, dword ptr [0xbfd65c]
006e9617 movss xmm1, dword ptr [0xb6aa3c]
006e961f push 0
006e9621 push 0
006e9623 mov ecx, dword ptr [eax + 0x18190]
006e9629 mov eax, dword ptr [edi + 0x24]
006e962c cdq
006e962d push dword ptr [edi + 0x14]
006e9630 mov ecx, dword ptr [ecx + 0xc]
006e9633 idiv ecx
006e9635 mov eax, dword ptr [edi + 0x24]
006e9638 push dword ptr [edi + 8]
006e963b movd xmm0, edx
006e963f cdq
006e9640 idiv ecx
006e9642 cvtdq2ps xmm0, xmm0
006e9645 mov edx, dword ptr [edi + 4]
006e9648 lea ecx, [ebp - 0x40]
006e964b mulss xmm0, xmm1
006e964f addss xmm0, xmm1
006e9653 movss dword ptr [ebp - 0x40], xmm0
006e9658 movd xmm0, eax
006e965c cvtdq2ps xmm0, xmm0
006e965f mulss xmm0, xmm1
006e9663 addss xmm0, dword ptr [0xb6ab20]
006e966b movss dword ptr [ebp - 0x3c], xmm0
006e9670 call 0x6eaff0
006e9675 add esp, 0x10
006e9678 mov ecx, edi
006e967a call 0x6eaed0
006e967f mov ecx, dword ptr [edi + 0x24]
006e9682 call 0x6ed410
006e9687 mov ecx, dword ptr [ebp - 4]
006e968a mov al, 1
006e968c pop edi
006e968d pop esi
006e968e xor ecx, ebp
006e9690 pop ebx
006e9691 call 0x9eacd7
006e9696 mov esp, ebp
006e9698 pop ebp
006e9699 ret 4
006e969c int3
006e969d int3
006e969e int3
006e969f int3
