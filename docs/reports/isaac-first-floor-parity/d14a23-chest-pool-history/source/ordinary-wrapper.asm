007015e9 imul eax, esi, 0x34
007015ec lea ecx, [ebp - 0xa4]
007015f2 lea esi, [edi + 4]
007015f5 add esi, eax
007015f7 mov dword ptr [ebp - 0x80], esi
007015fa call 0x7a7db0
007015ff fmul dword ptr [esi]
00701601 mov ecx, edi
00701603 push dword ptr [ebp - 0x74]
00701606 push esi
00701607 fstp dword ptr [ebp - 0x78]
0070160a movss xmm1, dword ptr [ebp - 0x78]
0070160f call 0x700c60
00701614 mov dword ptr [ebp - 0x78], eax
00701617 mov esi, 0x14
0070161c test eax, eax
0070161e je 0x7016f1
00701624 mov edx, dword ptr [ebp - 0xa4]
0070162a mov dword ptr [ebp - 0x7c], edx
0070162d nop dword ptr [eax]
00701630 cmp byte ptr [eax + 0x14], 0
00701634 jne 0x70171c
0070163a mov eax, esi
0070163c dec esi
0070163d test eax, eax
0070163f jle 0x701719
00701645 cmp byte ptr [ebp - 0x6d], 0
00701649 je 0x70166d
0070164b lea eax, [ebp - 0x94]
00701651 mov ecx, edi
00701653 push eax
00701654 call 0x704ad0
00701659 mov edx, dword ptr [ebp - 0x7c]
0070165c mov dword ptr [edi + 0x650], eax
00701662 imul eax, eax, 0x34
00701665 add eax, 4
00701668 add eax, edi
0070166a mov dword ptr [ebp - 0x80], eax
0070166d test edx, edx
0070166f jne 0x701684
00701671 push 0xb4d6c4
00701676 push 3
00701678 call 0x95e330
0070167d add esp, 8
00701680 int3
00701681 mov edx, dword ptr [ebp - 0x7c]
00701684 mov ecx, dword ptr [ebp - 0xa0]
0070168a mov eax, edx
0070168c shr eax, cl
0070168e mov ecx, dword ptr [ebp - 0x9c]
00701694 xor eax, edx
00701696 mov edx, eax
00701698 shl edx, cl
0070169a mov ecx, dword ptr [ebp - 0x98]
007016a0 xor edx, eax
007016a2 mov eax, edx
007016a4 shr eax, cl
007016a6 mov ecx, edi
007016a8 xor eax, edx
007016aa push dword ptr [ebp - 0x74]
007016ad mov dword ptr [ebp - 0x7c], eax
007016b0 mov dword ptr [ebp - 0xa4], eax
007016b6 movd xmm0, eax
007016ba cvtdq2pd xmm0, xmm0
007016be shr eax, 0x1f
007016c1 addsd xmm0, qword ptr [eax*8 + 0xb6c940]
007016ca mov eax, dword ptr [ebp - 0x80]
007016cd push eax
007016ce cvtpd2ps xmm1, xmm0
007016d2 mulss xmm1, dword ptr [0xb6a198]
007016da mulss xmm1, dword ptr [eax]
007016de call 0x700c60
007016e3 mov edx, dword ptr [ebp - 0x7c]
007016e6 mov dword ptr [ebp - 0x78], eax
007016e9 test eax, eax
007016eb jne 0x701630
007016f1 mov esi, dword ptr [ebp + 0x14]
007016f4 test esi, esi
007016f6 jne 0x7017e2
007016fc cmp dword ptr [ebp + 8], esi
007016ff je 0x7017dd
00701705 push esi
00701706 push dword ptr [ebp - 0x74]
00701709 mov ecx, edi
0070170b push ebx
0070170c push esi
0070170d call 0x701230
00701712 mov esi, eax
00701714 jmp 0x7017e2
00701719 mov eax, dword ptr [ebp - 0x78]
0070171c test esi, esi
0070171e je 0x7016f1
00701720 cmp byte ptr [ebp - 0x84], 0
00701727 je 0x701742
00701729 mov esi, dword ptr [eax]
0070172b mov edx, esi
0070172d mov ecx, dword ptr [edi + 0x68c]
00701733 and esi, 0x1f
00701736 shr edx, 5
00701739 mov eax, dword ptr [ecx + edx*4]
0070173c bts eax, esi
0070173f mov dword ptr [ecx + edx*4], eax
00701742 mov eax, dword ptr [edi + 0x67c]
00701748 test byte ptr [eax + 4], 2
0070174c jne 0x7017d6
00701752 mov eax, dword ptr [edi + 0x68c]
00701758 test byte ptr [eax + 4], 2
0070175c jne 0x7017d6
0070175e cmp byte ptr [ebp - 0xa8], 0
00701765 jne 0x7017d6
00701767 mov eax, dword ptr [0xbfd680]
0070176c mov ecx, dword ptr [eax + 0x29e84]
00701772 mov eax, dword ptr [eax + 0x29e88]
00701778 sub eax, ecx
0070177a and eax, 0xfffffffc
0070177d cmp eax, 0x84
00701782 jg 0x701788
00701784 xor ecx, ecx
00701786 jmp 0x70178e
00701788 mov ecx, dword ptr [ecx + 0x84]
0070178e push 0
00701790 call 0x700a20
00701795 test al, al
00701797 je 0x7017d6
00701799 mov esi, dword ptr [ebp - 0x80]
0070179c movss xmm0, dword ptr [esi]
007017a0 call 0x9eb8a0
007017a5 push eax
007017a6 lea ecx, [ebp - 0xa4]
007017ac call 0x7a7d50
007017b1 cmp eax, dword ptr [esi + 0x30]
007017b4 jge 0x7017d6
007017b6 cmp byte ptr [ebp - 0x84], 0
007017bd je 0x7017cf
007017bf mov ecx, dword ptr [edi + 0x68c]
007017c5 mov eax, dword ptr [ecx + 4]
007017c8 bts eax, 1
007017cc mov dword ptr [ecx + 4], eax
007017cf mov esi, 0x21
007017d4 jmp 0x7017e2
007017d6 mov esi, dword ptr [ebp - 0x78]
007017d9 mov esi, dword ptr [esi]
007017db jmp 0x7017e2
007017dd mov esi, 0x19
