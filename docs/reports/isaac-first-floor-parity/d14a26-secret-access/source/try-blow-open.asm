006e02b0 push ebp
006e02b1 mov ebp, esp
006e02b3 and esp, 0xfffffff8
006e02b6 sub esp, 0x3c
006e02b9 mov eax, dword ptr [0xbaa3b4]
006e02be xor eax, esp
006e02c0 mov dword ptr [esp + 0x38], eax
006e02c4 push ebx
006e02c5 mov ebx, ecx
006e02c7 push esi
006e02c8 push edi
006e02c9 test byte ptr [ebx + 0x288], 0x10
006e02d0 je 0x6e034e
006e02d2 cmp dword ptr [ebx + 0xc], 2
006e02d6 je 0x6e099c
006e02dc mov dword ptr [ebx + 8], 8
006e02e3 mov byte ptr [ebx + 0x279], 1
006e02ea mov dword ptr [ebx + 0xc], 2
006e02f1 call 0x6df520
006e02f6 mov esi, dword ptr [0xbfd680]
006e02fc lea ecx, [esp + 0xc]
006e0300 mov dword ptr [esp + 0xc], 0x262
006e0308 call 0x8b1340
006e030d sub esp, 8
006e0310 mov dword ptr [esp + 4], 0
006e0318 mov dword ptr [esp], 0x3f800000
006e031f push 0
006e0321 push 2
006e0323 push ecx
006e0324 mov dword ptr [esp], 0x3f800000
006e032b lea ecx, [esi + 0x29de0]
006e0331 push dword ptr [esp + 0x20]
006e0335 call 0x888de0
006e033a mov eax, dword ptr [0xbfd65c]
006e033f or dword ptr [eax + 0x1822c], 0x800000
006e0349 jmp 0x6e0a53
006e034e call 0x6dd9b0
006e0353 cmp eax, 4
006e0356 jne 0x6e0542
006e035c mov eax, dword ptr [ebp + 0xc]
006e035f test eax, eax
006e0361 je 0x6e099c
006e0367 cmp dword ptr [eax + 0x28], 3
006e036b jne 0x6e099c
006e0371 cmp dword ptr [eax + 0x2c], 0xdf
006e0378 jne 0x6e099c
006e037e mov edi, dword ptr [0xbfd65c]
006e0384 movss xmm1, dword ptr [0xb6aa3c]
006e038c mov eax, dword ptr [edi + 0x18190]
006e0392 mov ecx, dword ptr [eax + 0xc]
006e0395 mov eax, dword ptr [ebx + 0x24]
006e0398 cdq
006e0399 idiv ecx
006e039b mov eax, dword ptr [ebx + 0x24]
006e039e movd xmm0, edx
006e03a2 cdq
006e03a3 idiv ecx
006e03a5 cvtdq2ps xmm0, xmm0
006e03a8 mulss xmm0, xmm1
006e03ac addss xmm0, xmm1
006e03b0 movss dword ptr [esp + 0x10], xmm0
006e03b6 movd xmm0, eax
006e03ba cvtdq2ps xmm0, xmm0
006e03bd mulss xmm0, xmm1
006e03c1 addss xmm0, dword ptr [0xb6ab20]
006e03c9 movss dword ptr [esp + 0x14], xmm0
006e03cf call 0x6c3d90
006e03d4 mov ecx, 5
006e03d9 xor edx, edx
006e03db push 0xa
006e03dd push ecx
006e03de div ecx
006e03e0 lea ecx, [esp + 0x20]
006e03e4 mov dword ptr [esp], 0x47c35000
006e03eb call 0x402120
006e03f0 push eax
006e03f1 push ecx
006e03f2 mov dword ptr [esp], 0x41000000
006e03f9 lea eax, [edx + 6]
006e03fc push eax
006e03fd push 4
006e03ff lea eax, [esp + 0x28]
006e0403 mov ecx, edi
006e0405 push eax
006e0406 call 0x6d57a0
006e040b call 0x6c3d90
006e0410 mov ecx, 6
006e0415 xor edx, edx
006e0417 push 0
006e0419 push ecx
006e041a div ecx
006e041c lea ecx, [esp + 0x20]
006e0420 mov dword ptr [esp], 0x47c35000
006e0427 call 0x402120
006e042c push eax
006e042d push ecx
006e042e mov ecx, dword ptr [0xbfd65c]
006e0434 lea eax, [edx + 9]
006e0437 mov dword ptr [esp], 0x41000000
006e043e push eax
006e043f push 5
006e0441 lea eax, [esp + 0x28]
006e0445 push eax
006e0446 call 0x6d57a0
006e044b call 0x6c3d90
006e0450 mov ecx, dword ptr [0xbfd65c]
006e0456 push 0
006e0458 push eax
006e0459 push 0
006e045b push 0
006e045d push 0xc02fec
006e0462 lea eax, [esp + 0x24]
006e0466 push eax
006e0467 push 2
006e0469 push 0x3e8
006e046e call 0x6d0ca0
006e0473 mov esi, eax
006e0475 push 0
006e0477 push 0xb44f1c
006e047c lea ecx, [esi + 0x3c]
006e047f call 0x4054f0
006e0484 mov dword ptr [esi + 0x2b0], 0x40a00000
006e048e mov esi, dword ptr [0xbfd680]
006e0494 mov dword ptr [ebx + 8], 8
006e049b mov byte ptr [ebx + 0x279], 1
006e04a2 mov dword ptr [ebx + 0xc], 2
006e04a9 mov dword ptr [esp + 0xc], 0x4d
006e04b1 lea ecx, [esp + 0xc]
006e04b5 call 0x8b1340
006e04ba sub esp, 8
006e04bd mov dword ptr [esp + 4], 0
006e04c5 mov dword ptr [esp], 0x3f800000
006e04cc push 0
006e04ce push 2
006e04d0 push ecx
006e04d1 mov dword ptr [esp], 0x3f800000
006e04d8 lea ecx, [esi + 0x29de0]
006e04de push dword ptr [esp + 0x20]
006e04e2 call 0x888de0
006e04e7 mov esi, dword ptr [0xbfd680]
006e04ed lea ecx, [esp + 0xc]
006e04f1 mov dword ptr [esp + 0xc], 0x1c
006e04f9 call 0x8b1340
006e04fe sub esp, 8
006e0501 mov dword ptr [esp + 4], 0
006e0509 mov dword ptr [esp], 0x3f800000
006e0510 push 0
006e0512 push 2
006e0514 push ecx
006e0515 mov dword ptr [esp], 0x3f800000
006e051c lea ecx, [esi + 0x29de0]
006e0522 push dword ptr [esp + 0x20]
006e0526 call 0x888de0
006e052b mov ecx, ebx
006e052d call 0x6df520
006e0532 mov ecx, dword ptr [0xbfd65c]
006e0538 call 0x70cdf0
006e053d jmp 0x6e0a53
006e0542 mov eax, dword ptr [ebx + 0x15c]
006e0548 cmp eax, 7
006e054b je 0x6e0557
006e054d cmp eax, 8
006e0550 je 0x6e0557
006e0552 cmp eax, 0x1d
006e0555 jne 0x6e058c
006e0557 mov ecx, dword ptr [0xbfd65c]
006e055d push -1
006e055f push dword ptr [ebx + 0x27c]
006e0565 call 0x70e0f0
006e056a cmp dword ptr [eax + 0x40], 0
006e056e jne 0x6e058c
006e0570 cmp dword ptr [ebx + 8], 7
006e0574 jne 0x6e058c
006e0576 mov ecx, dword ptr [0xbfd680]
006e057c sub esp, 8
006e057f push 0x55
006e0581 lea ecx, [ecx + 0x29a78]
006e0587 call 0x7a27b0
006e058c mov eax, dword ptr [ebx + 8]
006e058f cmp eax, 7
006e0592 je 0x6e0598
006e0594 test eax, eax
006e0596 jne 0x6e05af
006e0598 mov ecx, dword ptr [0xbfd65c]
006e059e push dword ptr [ebx + 0x154]
006e05a4 push dword ptr [ecx + 0x18194]
006e05aa call 0x717220
006e05af mov ecx, dword ptr [0xbfd65c]
006e05b5 mov eax, dword ptr [ecx + 0x243624]
006e05bb cmp eax, 2
006e05be je 0x6e05e8
006e05c0 cmp eax, 3
006e05c3 je 0x6e05e8
006e05c5 mov eax, dword ptr [ecx]
006e05c7 cmp eax, 0xb
006e05ca je 0x6e05d1
006e05cc cmp eax, 0xc
006e05cf jne 0x6e05e8
006e05d1 mov eax, dword ptr [ecx + 0x18190]
006e05d7 mov eax, dword ptr [eax + 4]
006e05da test byte ptr [eax + 0x44], 1
006e05de jne 0x6e05e8
006e05e0 mov eax, dword ptr [ebx + 8]
006e05e3 jmp 0x6e095a
006e05e8 cmp dword ptr [ebx + 0x15c], 0
006e05ef jne 0x6e05f9
006e05f1 mov eax, dword ptr [ebx + 8]
006e05f4 jmp 0x6e095a
006e05f9 cmp dword ptr [ebx + 0xc], 2
006e05fd jne 0x6e0607
006e05ff mov eax, dword ptr [ebx + 8]
006e0602 jmp 0x6e095a
006e0607 cmp dword ptr [ecx], 0xd
006e060a jne 0x6e0614
006e060c mov eax, dword ptr [ebx + 8]
006e060f jmp 0x6e095a
006e0614 push 1
006e0616 push 0
006e0618 add ecx, 0x1ba40
006e061e push 0x88
006e0623 call 0x91d550
006e0628 test eax, eax
006e062a je 0x6e0644
006e062c mov eax, dword ptr [ebx + 8]
006e062f cmp eax, 1
006e0632 je 0x6e0639
006e0634 cmp eax, 2
006e0637 jne 0x6e0644
006e0639 mov ecx, dword ptr [0xbfd65c]
006e063f jmp 0x6e0912
006e0644 mov esi, dword ptr [ebx + 0x158]
006e064a cmp esi, 1
006e064d jne 0x6e08a4
006e0653 cmp dword ptr [ebx + 0x15c], esi
006e0659 jne 0x6e08a9
006e065f mov eax, dword ptr [ebx + 8]
006e0662 cmp eax, esi
006e0664 je 0x6e08b2
006e066a cmp eax, 4
006e066d je 0x6e08b2
006e0673 cmp eax, 2
006e0676 je 0x6e08b2
006e067c cmp eax, 5
006e067f je 0x6e08b2
006e0685 cmp dword ptr [ebx + 0x158], 1
006e068c mov edi, 5
006e0691 jne 0x6e0703
006e0693 cmp dword ptr [ebx + 0x15c], 1
006e069a jne 0x6e0703
006e069c cmp dword ptr [ebx + 8], 3
006e06a0 je 0x6e0703
006e06a2 push edi
006e06a3 push 0xb446e8
006e06a8 lea ecx, [ebx + 0x28c]
006e06ae call 0x407c80
006e06b3 cmp byte ptr [ebp + 8], 0
006e06b7 je 0x6e0703
006e06b9 call 0x6c3d90
006e06be push 0
006e06c0 push ecx
006e06c1 xor edx, edx
006e06c3 mov dword ptr [esp], 0x47c35000
006e06ca div edi
006e06cc lea ecx, [esp + 0x20]
006e06d0 call 0x402120
006e06d5 push eax
006e06d6 push ecx
006e06d7 mov dword ptr [esp], 0x41000000
006e06de lea eax, [edx + 6]
006e06e1 push eax
006e06e2 push 0x1b
006e06e4 lea eax, [esp + 0x28]
006e06e8 mov ecx, ebx
006e06ea push eax
006e06eb call 0x6dae90
006e06f0 mov ecx, dword ptr [0xbfd65c]
006e06f6 push eax
006e06f7 call 0x6d57a0
006e06fc mov ecx, ebx
006e06fe call 0x6dff70
006e0703 mov ecx, dword ptr [ebx + 0x158]
006e0709 cmp ecx, 7
006e070c je 0x6e0734
006e070e mov eax, dword ptr [ebx + 0x15c]
006e0714 cmp eax, 7
006e0717 je 0x6e0734
006e0719 cmp ecx, 8
006e071c je 0x6e0734
006e071e cmp eax, 8
006e0721 je 0x6e0734
006e0723 push 0x1d
006e0725 mov ecx, ebx
006e0727 call 0x5b7550
006e072c test al, al
006e072e je 0x6e07de
006e0734 push 6
006e0736 push 0xb41d88
006e073b lea ecx, [ebx + 0x28c]
006e0741 call 0x407c80
006e0746 cmp byte ptr [ebp + 8], 0
006e074a je 0x6e07de
006e0750 call 0x6c3d90
006e0755 push 0
006e0757 push ecx
006e0758 xor edx, edx
006e075a mov dword ptr [esp], 0x47c35000
006e0761 div edi
006e0763 lea ecx, [esp + 0x20]
006e0767 call 0x402120
006e076c push eax
006e076d push ecx
006e076e mov dword ptr [esp], 0x41000000
006e0775 lea eax, [edx + 6]
006e0778 push eax
006e0779 push 4
006e077b lea eax, [esp + 0x28]
006e077f mov ecx, ebx
006e0781 push eax
006e0782 call 0x6dae90
006e0787 mov ecx, dword ptr [0xbfd65c]
006e078d push eax
006e078e call 0x6d57a0
006e0793 mov ecx, ebx
006e0795 call 0x6dff70
006e079a mov esi, dword ptr [0xbfd680]
006e07a0 lea ecx, [esp + 0xc]
006e07a4 mov dword ptr [esp + 0xc], 0x89
006e07ac call 0x8b1340
006e07b1 sub esp, 8
006e07b4 mov dword ptr [esp + 4], 0
006e07bc mov dword ptr [esp], 0x3f800000
006e07c3 push 0
006e07c5 push 2
006e07c7 push ecx
006e07c8 mov dword ptr [esp], 0x3f800000
006e07cf lea ecx, [esi + 0x29de0]
006e07d5 push dword ptr [esp + 0x20]
006e07d9 call 0x888de0
006e07de cmp dword ptr [ebx + 8], 3
006e07e2 jne 0x6e09b2
006e07e8 call 0x6c3d90
006e07ed xor edx, edx
006e07ef mov ecx, dword ptr [ebx + 0x24]
006e07f2 div edi
006e07f4 mov eax, dword ptr [0xbfd65c]
006e07f9 mov edi, edx
006e07fb movss xmm1, dword ptr [0xb6aa3c]
006e0803 push 0
006e0805 push ecx
006e0806 mov eax, dword ptr [eax + 0x18190]
006e080c mov dword ptr [esp], 0x47c35000
006e0813 mov esi, dword ptr [eax + 0xc]
006e0816 mov eax, ecx
006e0818 cdq
006e0819 idiv esi
006e081b mov eax, ecx
006e081d lea ecx, [esp + 0x20]
006e0821 movd xmm0, edx
006e0825 cdq
006e0826 idiv esi
006e0828 cvtdq2ps xmm0, xmm0
006e082b mulss xmm0, xmm1
006e082f addss xmm0, xmm1
006e0833 movss dword ptr [esp + 0x18], xmm0
006e0839 movd xmm0, eax
006e083d cvtdq2ps xmm0, xmm0
006e0840 mulss xmm0, xmm1
006e0844 addss xmm0, dword ptr [0xb6ab20]
006e084c movss dword ptr [esp + 0x1c], xmm0
006e0852 call 0x402120
006e0857 push eax
006e0858 push ecx
006e0859 mov ecx, dword ptr [0xbfd65c]
006e085f lea eax, [edi + 6]
006e0862 mov dword ptr [esp], 0x41000000
006e0869 push eax
006e086a push 0x1b
006e086c lea eax, [esp + 0x28]
006e0870 push eax
006e0871 call 0x6d57a0
006e0876 cmp dword ptr [ebx + 0xc], 1
006e087a jne 0x6e09b2
006e0880 mov ecx, ebx
006e0882 mov dword ptr [ebx + 0xc], 4
006e0889 call 0x6df520
006e088e xor al, al
006e0890 pop edi
006e0891 pop esi
006e0892 pop ebx
006e0893 mov ecx, dword ptr [esp + 0x38]
006e0897 xor ecx, esp
006e0899 call 0x9eacd7
006e089e mov esp, ebp
006e08a0 pop ebp
006e08a1 ret 8
006e08a4 cmp esi, 7
006e08a7 je 0x6e08cc
006e08a9 cmp dword ptr [ebx + 0x15c], 7
006e08b0 je 0x6e08cc
006e08b2 push 8
006e08b4 mov ecx, ebx
006e08b6 call 0x5b7550
006e08bb test al, al
006e08bd jne 0x6e08cc
006e08bf push 0x1d
006e08c1 mov ecx, ebx
006e08c3 call 0x5b7550
006e08c8 test al, al
006e08ca je 0x6e0948
006e08cc mov ecx, dword ptr [0xbfd65c]
006e08d2 cmp esi, 5
006e08d5 je 0x6e094e
006e08d7 cmp dword ptr [ebx + 0x15c], 5
006e08de je 0x6e094e
006e08e0 mov edx, dword ptr [ecx + 0x18190]
006e08e6 cmp byte ptr [edx + 0x711c], 0
006e08ed jne 0x6e08f4
006e08ef cmp esi, 6
006e08f2 jne 0x6e08fd
006e08f4 mov eax, dword ptr [edx + 4]
006e08f7 test byte ptr [eax + 0x44], 1
006e08fb je 0x6e094e
006e08fd cmp esi, 0xb
006e0900 jne 0x6e090f
006e0902 mov eax, dword ptr [edx + 4]
006e0905 mov eax, dword ptr [eax + 0x44]
006e0908 shr eax, 3
006e090b test al, 1
006e090d je 0x6e094e
006e090f mov eax, dword ptr [ebx + 8]
006e0912 cmp eax, 1
006e0915 je 0x6e0920
006e0917 cmp eax, 2
006e091a jne 0x6e0685
006e0920 push 1
006e0922 push 0
006e0924 add ecx, 0x1ba40
006e092a push 0x88
006e092f call 0x91d550
006e0934 test eax, eax
006e0936 je 0x6e0685
006e093c mov dword ptr [ebx + 8], 8
006e0943 jmp 0x6e0685
006e0948 mov ecx, dword ptr [0xbfd65c]
006e094e mov eax, dword ptr [ebx + 8]
006e0951 cmp eax, 3
006e0954 je 0x6e0685
006e095a cmp eax, 7
006e095d je 0x6e0963
006e095f test eax, eax
006e0961 jne 0x6e099c
006e0963 cmp dword ptr [ebx + 0x158], 6
006e096a je 0x6e0980
006e096c mov eax, dword ptr [ecx + 0x18190]
006e0972 cmp byte ptr [eax + 0x711c], 0
006e0979 mov eax, 8
006e097e je 0x6e0985
006e0980 mov eax, 4
006e0985 cmp byte ptr [ebp + 8], 0
006e0989 mov dword ptr [ebx + 8], eax
006e098c je 0x6e0995
006e098e mov ecx, ebx
006e0990 call 0x6dff70
006e0995 mov ecx, ebx
006e0997 call 0x6df520
006e099c xor al, al
006e099e pop edi
006e099f pop esi
006e09a0 pop ebx
006e09a1 mov ecx, dword ptr [esp + 0x38]
006e09a5 xor ecx, esp
006e09a7 call 0x9eacd7
006e09ac mov esp, ebp
006e09ae pop ebp
006e09af ret 8
006e09b2 mov ecx, dword ptr [ebx + 8]
006e09b5 cmp ecx, 1
006e09b8 je 0x6e0a26
006e09ba cmp ecx, 7
006e09bd jne 0x6e09d0
006e09bf mov eax, dword ptr [0xbfd65c]
006e09c4 mov eax, dword ptr [eax + 0x18190]
006e09ca cmp dword ptr [eax + 8], 6
006e09ce je 0x6e09e4
006e09d0 mov eax, dword ptr [0xbfd65c]
006e09d5 mov eax, dword ptr [eax + 0x18190]
006e09db cmp byte ptr [eax + 0x711c], 0
006e09e2 je 0x6e09ed
006e09e4 mov dword ptr [ebx + 8], 4
006e09eb jmp 0x6e0a26
006e09ed cmp ecx, 3
006e09f0 jne 0x6e0a11
006e09f2 movss xmm2, dword ptr [0xb6a614]
006e09fa sub esp, 8
006e09fd mov dword ptr [esp + 4], 0x3f800000
006e0a05 push 2
006e0a07 push 0x1e1
006e0a0c call 0x6dc6e0
006e0a11 mov dword ptr [ebx + 8], 8
006e0a18 mov byte ptr [ebx + 0x279], 1
006e0a1f mov dword ptr [ebx + 0xc], 2
006e0a26 mov ecx, ebx
006e0a28 call 0x6df520
006e0a2d mov ecx, dword ptr [0xbfd65c]
006e0a33 call 0x70cdf0
006e0a38 cmp byte ptr [ebp + 8], 0
006e0a3c je 0x6e0a53
006e0a3e mov ecx, dword ptr [0xbfd680]
006e0a44 push 1
006e0a46 push 0xc7
006e0a4b lea ecx, [ecx + 0x14]
006e0a4e call 0x884e40
006e0a53 mov ecx, dword ptr [esp + 0x44]
006e0a57 mov al, 1
006e0a59 pop edi
006e0a5a pop esi
006e0a5b pop ebx
006e0a5c xor ecx, esp
006e0a5e call 0x9eacd7
006e0a63 mov esp, ebp
006e0a65 pop ebp
006e0a66 ret 8
006e0a69 int3
006e0a6a int3
006e0a6b int3
006e0a6c int3
006e0a6d int3
006e0a6e int3
006e0a6f int3
