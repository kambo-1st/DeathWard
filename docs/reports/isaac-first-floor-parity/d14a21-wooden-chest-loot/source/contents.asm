006b3673 cmp edi, 0x3c
006b3676 je 0x6b368e
006b3678 cmp edi, 0x33
006b367b je 0x6b368e
006b367d cmp edi, 0x35
006b3680 je 0x6b368e
006b3682 mov byte ptr [ebp - 0xb9], 0
006b3689 cmp edi, 0x39
006b368c jne 0x6b3695
006b368e mov byte ptr [ebp - 0xb9], 1
006b3695 test dl, dl
006b3697 jne 0x6b4752
006b369d cmp edi, 0x39
006b36a0 jne 0x6b36b8
006b36a2 push 2
006b36a4 mov ecx, esi
006b36a6 call 0x7a7d50
006b36ab test eax, eax
006b36ad je 0x6b4752
006b36b3 mov eax, dword ptr [0xbfd65c]
006b36b8 xor ecx, ecx
006b36ba mov dword ptr [ebp - 0xa0], 0
006b36c4 cmp edi, 0x39
006b36c7 mov dword ptr [ebp - 0x9c], 0
006b36d1 mov dword ptr [ebp - 0x98], 0
006b36db sete cl
006b36de lea ecx, [ecx*4 + 1]
006b36e5 mov dword ptr [ebp - 0xa8], ecx
006b36eb cmp byte ptr [ebp - 0xb9], 0
006b36f2 mov byte ptr [ebp - 4], 5
006b36f6 je 0x6b37c7
006b36fc push 0x9f
006b3701 lea ecx, [eax + 0x1ba40]
006b3707 call 0x43dcd0
006b370c test al, al
006b370e je 0x6b37c7
006b3714 lea eax, [ebp - 0xc4]
006b371a mov dword ptr [ebp - 0xc4], 7
006b3724 push eax
006b3725 push 0
006b3727 lea ecx, [ebp - 0xa0]
006b372d mov dword ptr [ebp - 0xc0], 0x50
006b3737 call 0x48d900
006b373c cmp edi, 0x39
006b373f je 0x6b3bb3
006b3745 mov edx, dword ptr [ebp - 0x9c]
006b374b xor eax, eax
006b374d mov edi, dword ptr [ebp - 0xa0]
006b3753 mov ecx, edx
006b3755 sub ecx, edi
006b3757 sar ecx, 3
006b375a test ecx, ecx
006b375c je 0x6b376b
006b375e nop
006b3760 cmp dword ptr [edi + eax*8], 6
006b3764 je 0x6b37a2
006b3766 inc eax
006b3767 cmp eax, ecx
006b3769 jb 0x6b3760
006b376b mov dword ptr [ebp - 0xc4], 6
006b3775 mov dword ptr [ebp - 0xc0], 0x14
006b377f cmp edx, dword ptr [ebp - 0x98]
006b3785 je 0x6b37ba
006b3787 mov dword ptr [edx], 6
006b378d mov dword ptr [edx + 4], 0x14
006b3794 add edx, 8
006b3797 mov dword ptr [ebp - 0x9c], edx
006b379d jmp 0x6b3bb3
006b37a2 add dword ptr [edi + eax*8 + 4], 0x14
006b37a7 jns 0x6b3bb3
006b37ad mov dword ptr [edi + eax*8 + 4], 0
006b37b5 jmp 0x6b3bb3
006b37ba lea eax, [ebp - 0xc4]
006b37c0 push eax
006b37c1 push edx
006b37c2 jmp 0x6b3ba8
006b37c7 lea eax, [ebp - 0xc4]
006b37cd mov dword ptr [ebp - 0xc4], 0
006b37d7 push eax
006b37d8 push 0
006b37da lea ecx, [ebp - 0xa0]
006b37e0 mov dword ptr [ebp - 0xc0], 0xa
006b37ea call 0x48d900
006b37ef mov eax, dword ptr [ebp - 0x9c]
006b37f5 mov ecx, dword ptr [ebp - 0xa0]
006b37fb cmp edi, 0x39
006b37fe je 0x6b3924
006b3804 mov dword ptr [ebp - 0xa4], eax
006b380a xor edx, edx
006b380c sub dword ptr [ebp - 0xa4], ecx
006b3812 sar dword ptr [ebp - 0xa4], 3
006b3819 cmp dword ptr [ebp - 0xa4], edx
006b381f jbe 0x6b3830
006b3821 cmp dword ptr [ecx + edx*8], 1
006b3825 je 0x6b3864
006b3827 inc edx
006b3828 cmp edx, dword ptr [ebp - 0xa4]
006b382e jb 0x6b3821
006b3830 mov dword ptr [ebp - 0xc4], 1
006b383a mov dword ptr [ebp - 0xc0], 1
006b3844 cmp eax, dword ptr [ebp - 0x98]
006b384a je 0x6b3875
006b384c mov dword ptr [eax], 1
006b3852 mov dword ptr [eax + 4], 1
006b3859 add eax, 8
006b385c mov dword ptr [ebp - 0x9c], eax
006b3862 jmp 0x6b3894
006b3864 add dword ptr [ecx + edx*8 + 4], 1
006b3869 jns 0x6b3894
006b386b mov dword ptr [ecx + edx*8 + 4], 0
006b3873 jmp 0x6b3894
006b3875 lea ecx, [ebp - 0xc4]
006b387b push ecx
006b387c push eax
006b387d lea ecx, [ebp - 0xa0]
006b3883 call 0x48d900
006b3888 mov eax, dword ptr [ebp - 0x9c]
006b388e mov ecx, dword ptr [ebp - 0xa0]
006b3894 mov dword ptr [ebp - 0xa4], eax
006b389a xor edx, edx
006b389c sub dword ptr [ebp - 0xa4], ecx
006b38a2 sar dword ptr [ebp - 0xa4], 3
006b38a9 cmp dword ptr [ebp - 0xa4], edx
006b38af jbe 0x6b38c0
006b38b1 cmp dword ptr [ecx + edx*8], 2
006b38b5 je 0x6b38f4
006b38b7 inc edx
006b38b8 cmp edx, dword ptr [ebp - 0xa4]
006b38be jb 0x6b38b1
006b38c0 mov dword ptr [ebp - 0xc4], 2
006b38ca mov dword ptr [ebp - 0xc0], 1
006b38d4 cmp eax, dword ptr [ebp - 0x98]
006b38da je 0x6b3905
006b38dc mov dword ptr [eax], 2
006b38e2 mov dword ptr [eax + 4], 1
006b38e9 add eax, 8
006b38ec mov dword ptr [ebp - 0x9c], eax
006b38f2 jmp 0x6b3924
006b38f4 add dword ptr [ecx + edx*8 + 4], 1
006b38f9 jns 0x6b3924
006b38fb mov dword ptr [ecx + edx*8 + 4], 0
006b3903 jmp 0x6b3924
006b3905 lea ecx, [ebp - 0xc4]
006b390b push ecx
006b390c push eax
006b390d lea ecx, [ebp - 0xa0]
006b3913 call 0x48d900
006b3918 mov eax, dword ptr [ebp - 0x9c]
006b391e mov ecx, dword ptr [ebp - 0xa0]
006b3924 xor edx, edx
006b3926 cmp byte ptr [ebp - 0xb9], dl
006b392c je 0x6b3abe
006b3932 mov dword ptr [ebp - 0xa4], eax
006b3938 sub dword ptr [ebp - 0xa4], ecx
006b393e sar dword ptr [ebp - 0xa4], 3
006b3945 cmp dword ptr [ebp - 0xa4], edx
006b394b jbe 0x6b395f
006b394d nop dword ptr [eax]
006b3950 cmp dword ptr [ecx + edx*8], 5
006b3954 je 0x6b3993
006b3956 inc edx
006b3957 cmp edx, dword ptr [ebp - 0xa4]
006b395d jb 0x6b3950
006b395f mov dword ptr [ebp - 0xc4], 5
006b3969 mov dword ptr [ebp - 0xc0], 0xa
006b3973 cmp eax, dword ptr [ebp - 0x98]
006b3979 je 0x6b39a4
006b397b mov dword ptr [eax], 5
006b3981 mov dword ptr [eax + 4], 0xa
006b3988 add eax, 8
006b398b mov dword ptr [ebp - 0x9c], eax
006b3991 jmp 0x6b39c3
006b3993 add dword ptr [ecx + edx*8 + 4], 0xa
006b3998 jns 0x6b39c3
006b399a mov dword ptr [ecx + edx*8 + 4], 0
006b39a2 jmp 0x6b39c3
006b39a4 lea ecx, [ebp - 0xc4]
006b39aa push ecx
006b39ab push eax
006b39ac lea ecx, [ebp - 0xa0]
006b39b2 call 0x48d900
006b39b7 mov eax, dword ptr [ebp - 0x9c]
006b39bd mov ecx, dword ptr [ebp - 0xa0]
006b39c3 cmp edi, 0x39
006b39c6 je 0x6b3a4f
006b39cc mov edi, eax
006b39ce xor edx, edx
006b39d0 sub edi, ecx
006b39d2 sar edi, 3
006b39d5 test edi, edi
006b39d7 je 0x6b39eb
006b39d9 nop dword ptr [eax]
006b39e0 cmp dword ptr [ecx + edx*8], 6
006b39e4 je 0x6b3a1f
006b39e6 inc edx
006b39e7 cmp edx, edi
006b39e9 jb 0x6b39e0
006b39eb mov dword ptr [ebp - 0xc4], 6
006b39f5 mov dword ptr [ebp - 0xc0], 0x14
006b39ff cmp eax, dword ptr [ebp - 0x98]
006b3a05 je 0x6b3a30
006b3a07 mov dword ptr [eax], 6
006b3a0d mov dword ptr [eax + 4], 0x14
006b3a14 add eax, 8
006b3a17 mov dword ptr [ebp - 0x9c], eax
006b3a1d jmp 0x6b3a4f
006b3a1f add dword ptr [ecx + edx*8 + 4], 0x14
006b3a24 jns 0x6b3a4f
006b3a26 mov dword ptr [ecx + edx*8 + 4], 0
006b3a2e jmp 0x6b3a4f
006b3a30 lea ecx, [ebp - 0xc4]
006b3a36 push ecx
006b3a37 push eax
006b3a38 lea ecx, [ebp - 0xa0]
006b3a3e call 0x48d900
006b3a43 mov eax, dword ptr [ebp - 0x9c]
006b3a49 mov ecx, dword ptr [ebp - 0xa0]
006b3a4f mov edi, eax
006b3a51 xor edx, edx
006b3a53 sub edi, ecx
006b3a55 sar edi, 3
006b3a58 test edi, edi
006b3a5a je 0x6b3a6b
006b3a5c nop dword ptr [eax]
006b3a60 cmp dword ptr [ecx + edx*8], 3
006b3a64 je 0x6b3aa6
006b3a66 inc edx
006b3a67 cmp edx, edi
006b3a69 jb 0x6b3a60
006b3a6b mov dword ptr [ebp - 0xc4], 3
006b3a75 mov dword ptr [ebp - 0xc0], 0x3a
006b3a7f cmp eax, dword ptr [ebp - 0x98]
006b3a85 je 0x6b3ba0
006b3a8b mov dword ptr [eax], 3
006b3a91 mov dword ptr [eax + 4], 0x3a
006b3a98 add eax, 8
006b3a9b mov dword ptr [ebp - 0x9c], eax
006b3aa1 jmp 0x6b3bb3
006b3aa6 add dword ptr [ecx + edx*8 + 4], 0x3a
006b3aab jns 0x6b3bb3
006b3ab1 mov dword ptr [ecx + edx*8 + 4], 0
006b3ab9 jmp 0x6b3bb3
006b3abe mov edi, eax
006b3ac0 sub edi, ecx
006b3ac2 sar edi, 3
006b3ac5 test edi, edi
006b3ac7 je 0x6b3adb
006b3ac9 nop dword ptr [eax]
006b3ad0 cmp dword ptr [ecx + edx*8], 4
006b3ad4 je 0x6b3b0f
006b3ad6 inc edx
006b3ad7 cmp edx, edi
006b3ad9 jb 0x6b3ad0
006b3adb mov dword ptr [ebp - 0xc4], 4
006b3ae5 mov dword ptr [ebp - 0xc0], 0xa
006b3aef cmp eax, dword ptr [ebp - 0x98]
006b3af5 je 0x6b3b20
006b3af7 mov dword ptr [eax], 4
006b3afd mov dword ptr [eax + 4], 0xa
006b3b04 add eax, 8
006b3b07 mov dword ptr [ebp - 0x9c], eax
006b3b0d jmp 0x6b3b3f
006b3b0f add dword ptr [ecx + edx*8 + 4], 0xa
006b3b14 jns 0x6b3b3f
006b3b16 mov dword ptr [ecx + edx*8 + 4], 0
006b3b1e jmp 0x6b3b3f
006b3b20 lea ecx, [ebp - 0xc4]
006b3b26 push ecx
006b3b27 push eax
006b3b28 lea ecx, [ebp - 0xa0]
006b3b2e call 0x48d900
006b3b33 mov eax, dword ptr [ebp - 0x9c]
006b3b39 mov ecx, dword ptr [ebp - 0xa0]
006b3b3f mov edi, eax
006b3b41 xor edx, edx
006b3b43 sub edi, ecx
006b3b45 sar edi, 3
006b3b48 test edi, edi
006b3b4a je 0x6b3b5b
006b3b4c nop dword ptr [eax]
006b3b50 cmp dword ptr [ecx + edx*8], 3
006b3b54 je 0x6b3b8f
006b3b56 inc edx
006b3b57 cmp edx, edi
006b3b59 jb 0x6b3b50
006b3b5b mov dword ptr [ebp - 0xc4], 3
006b3b65 mov dword ptr [ebp - 0xc0], 0x4e
006b3b6f cmp eax, dword ptr [ebp - 0x98]
006b3b75 je 0x6b3ba0
006b3b77 mov dword ptr [eax], 3
006b3b7d mov dword ptr [eax + 4], 0x4e
006b3b84 add eax, 8
006b3b87 mov dword ptr [ebp - 0x9c], eax
006b3b8d jmp 0x6b3bb3
006b3b8f add dword ptr [ecx + edx*8 + 4], 0x4e
006b3b94 jns 0x6b3bb3
006b3b96 mov dword ptr [ecx + edx*8 + 4], 0
006b3b9e jmp 0x6b3bb3
006b3ba0 lea ecx, [ebp - 0xc4]
006b3ba6 push ecx
006b3ba7 push eax
006b3ba8 lea ecx, [ebp - 0xa0]
006b3bae call 0x48d900
006b3bb3 mov dword ptr [ebp - 0xe0], 0
006b3bbd mov edi, 4
006b3bc2 mov ecx, esi
006b3bc4 call 0x7a7e20
006b3bc9 movq xmm0, qword ptr [0xa08c44]
006b3bd1 sub esp, 0x10
006b3bd4 mov ecx, esp
006b3bd6 mov dword ptr [ecx], eax
006b3bd8 mov eax, dword ptr [0xa08c4c]
006b3bdd movq qword ptr [ecx + 4], xmm0
006b3be2 mov dword ptr [ecx + 0xc], eax
006b3be5 lea ecx, [ebp - 0xa0]
006b3beb call 0x489420
006b3bf0 mov dword ptr [ebp - 0xc0], eax
006b3bf6 cmp eax, 7
006b3bf9 ja 0x6b4710
006b3bff jmp dword ptr [eax*4 + 0x6b486c]
006b3c06 mov ecx, esi
006b3c08 call 0x7a7e20
006b3c0d push 0
006b3c0f push eax
006b3c10 push 0
006b3c12 push 0x15e
006b3c17 push 5
006b3c19 lea ecx, [ebp - 0xd8]
006b3c1f call 0x68f5d0
006b3c24 jmp 0x6b4710
006b3c29 mov ecx, esi
006b3c2b call 0x7a7e20
006b3c30 push 0
006b3c32 push eax
006b3c33 push 0
006b3c35 push 0x32
006b3c37 push 5
006b3c39 lea ecx, [ebp - 0xd8]
006b3c3f call 0x68f5d0
006b3c44 jmp 0x6b4710
006b3c49 mov ecx, esi
006b3c4b call 0x7a7e20
006b3c50 push 0
006b3c52 push eax
006b3c53 push 0
006b3c55 push 0x3c
006b3c57 push 5
006b3c59 lea ecx, [ebp - 0xd8]
006b3c5f call 0x68f5d0
006b3c64 jmp 0x6b4710
006b3c69 cmp byte ptr [ebp - 0xb9], 0
006b3c70 mov ecx, 7
006b3c75 mov eax, edi
006b3c77 cmovne eax, ecx
006b3c7a mov ecx, esi
006b3c7c push eax
006b3c7d call 0x7a7d50
006b3c82 mov edi, 2
006b3c87 mov ecx, esi
006b3c89 cmp eax, edi
006b3c8b push 3
006b3c8d cmovg edi, eax
006b3c90 mov dword ptr [ebp - 0xa4], edi
006b3c96 call 0x7a7d50
006b3c9b test eax, eax
006b3c9d je 0x6b3dc7
006b3ca3 mov eax, dword ptr [ebp - 0xf0]
006b3ca9 test eax, eax
006b3cab je 0x6b3cd4
006b3cad push 2
006b3caf mov ecx, eax
006b3cb1 call 0x7a7d50
006b3cb6 test eax, eax
006b3cb8 jne 0x6b3cd4
006b3cba mov ecx, dword ptr [ebp - 0xf0]
006b3cc0 call 0x7a7e20
006b3cc5 push 0
006b3cc7 push eax
006b3cc8 push 0
006b3cca push 0x12c
006b3ccf jmp 0x6b3d98
006b3cd4 mov eax, dword ptr [ebp - 0xdc]
006b3cda test eax, eax
006b3cdc je 0x6b3d02
006b3cde push 2
006b3ce0 mov ecx, eax
006b3ce2 call 0x7a7d50
006b3ce7 test eax, eax
006b3ce9 jne 0x6b3d02
006b3ceb mov ecx, dword ptr [ebp - 0xdc]
006b3cf1 call 0x7a7e20
006b3cf6 push 0
006b3cf8 push eax
006b3cf9 push 0
006b3cfb push 0x46
006b3cfd jmp 0x6b3d98
006b3d02 mov eax, dword ptr [ebp - 0xf4]
006b3d08 test eax, eax
006b3d0a je 0x6b3d2d
006b3d0c push 2
006b3d0e mov ecx, eax
006b3d10 call 0x7a7d50
006b3d15 test eax, eax
006b3d17 jne 0x6b3d2d
006b3d19 mov ecx, dword ptr [ebp - 0xf4]
006b3d1f call 0x7a7e20
006b3d24 push 0
006b3d26 push eax
006b3d27 push 0
006b3d29 push 0x28
006b3d2b jmp 0x6b3d98
006b3d2d mov eax, dword ptr [ebp - 0x100]
006b3d33 test eax, eax
006b3d35 je 0x6b3d6f
006b3d37 push 2
006b3d39 mov ecx, eax
006b3d3b call 0x7a7d50
006b3d40 test eax, eax
006b3d42 jne 0x6b3d6f
006b3d44 mov eax, dword ptr [ebp - 0xec]
006b3d4a test eax, eax
006b3d4c je 0x6b3d5b
006b3d4e push 5
006b3d50 mov ecx, eax
006b3d52 call 0x7a7d50
006b3d57 test eax, eax
006b3d59 jne 0x6b3d6f
006b3d5b mov ecx, dword ptr [ebp - 0x100]
006b3d61 call 0x7a7e20
006b3d66 push 0
006b3d68 push eax
006b3d69 push 0
006b3d6b push 0xa
006b3d6d jmp 0x6b3d98
006b3d6f mov eax, dword ptr [ebp - 0xfc]
006b3d75 test eax, eax
006b3d77 je 0x6b3da5
006b3d79 push 2
006b3d7b mov ecx, eax
006b3d7d call 0x7a7d50
006b3d82 test eax, eax
006b3d84 jne 0x6b3da5
006b3d86 mov ecx, dword ptr [ebp - 0xfc]
006b3d8c call 0x7a7e20
006b3d91 push 0
006b3d93 push eax
006b3d94 push 0
006b3d96 push 0x1e
006b3d98 push 5
006b3d9a lea ecx, [ebp - 0xd8]
006b3da0 call 0x68f5d0
006b3da5 mov ecx, dword ptr [0xbfd65c]
006b3dab push 1
006b3dad push 0
006b3daf push 0x2a
006b3db1 lea ecx, [ecx + 0x1ba40]
006b3db7 call 0x91d550
006b3dbc test eax, eax
006b3dbe je 0x6b3dc7
006b3dc0 inc edi
006b3dc1 mov dword ptr [ebp - 0xa4], edi
006b3dc7 mov ecx, dword ptr [0xbfd65c]
006b3dcd push 1
006b3dcf add ecx, 0x1ba40
006b3dd5 push ecx
006b3dd6 push 0xc7
006b3ddb call 0x91d340
006b3de0 test eax, eax
006b3de2 je 0x6b3dec
006b3de4 add edi, edi
006b3de6 mov dword ptr [ebp - 0xa4], edi
006b3dec mov ecx, dword ptr [0xbfd65c]
006b3df2 push 1
006b3df4 push 0
006b3df6 push 0x4c
006b3df8 lea ecx, [ecx + 0x1ba40]
006b3dfe call 0x91d550
006b3e03 test eax, eax
006b3e05 je 0x6b3ea4
006b3e0b mov edx, dword ptr [esi]
006b3e0d movq xmm0, qword ptr [0xa08af4]
006b3e15 mov eax, dword ptr [0xa08afc]
006b3e1a mov dword ptr [ebp - 0xe4], edx
006b3e20 movq qword ptr [ebp - 0x174], xmm0
006b3e28 mov dword ptr [ebp - 0xa4], eax
006b3e2e test edx, edx
006b3e30 jne 0x6b3e48
006b3e32 push 0xb4d6c4
006b3e37 push 3
006b3e39 call 0x95e330
006b3e3e add esp, 8
006b3e41 int3
006b3e42 mov edx, dword ptr [ebp - 0xe4]
006b3e48 mov ecx, dword ptr [ebp - 0x174]
006b3e4e mov eax, edx
006b3e50 shr eax, cl
006b3e52 mov ecx, dword ptr [ebp - 0x170]
006b3e58 xor eax, edx
006b3e5a mov edx, eax
006b3e5c shl edx, cl
006b3e5e mov ecx, dword ptr [ebp - 0xa4]
006b3e64 xor edx, eax
006b3e66 mov eax, edx
006b3e68 shr eax, cl
006b3e6a xor eax, edx
006b3e6c and eax, 1
006b3e6f jne 0x6b3e7b
006b3e71 add edi, edi
006b3e73 mov dword ptr [ebp - 0xa4], edi
006b3e79 jmp 0x6b3ea4
006b3e7b push 0
006b3e7d push ecx
006b3e7e mov ecx, esi
006b3e80 call 0x7a7e20
006b3e85 add esp, 4
006b3e88 lea ecx, [ebp - 0xd8]
006b3e8e push eax
006b3e8f push 0
006b3e91 push 0
006b3e93 push 0x12
006b3e95 call 0x68f5d0
006b3e9a mov dword ptr [ebp - 0xa4], 0
006b3ea4 mov dword ptr [ebp - 0xb8], 0
006b3eae mov dword ptr [ebp - 0xb4], 0
006b3eb8 mov dword ptr [ebp - 0xb0], 0
006b3ec2 mov byte ptr [ebp - 4], 6
006b3ec6 lea ecx, [ebp - 0xb8]
006b3ecc cmp dword ptr [ebp - 0xc0], 7
006b3ed3 jne 0x6b4315
006b3ed9 lea eax, [ebp - 0x160]
006b3edf mov dword ptr [ebp - 0x160], 0
006b3ee9 push eax
006b3eea push 0
006b3eec mov dword ptr [ebp - 0x15c], 0x19
006b3ef6 call 0x48d900
006b3efb cmp dword ptr [ebp - 0xec], 0
006b3f02 mov ecx, 4
006b3f07 mov edx, dword ptr [ebp - 0xb4]
006b3f0d mov eax, 0x14
006b3f12 cmovne eax, ecx
006b3f15 mov edi, edx
006b3f17 mov ecx, dword ptr [ebp - 0xb8]
006b3f1d sub edi, ecx
006b3f1f mov dword ptr [ebp - 0xe4], eax
006b3f25 xor eax, eax
006b3f27 sar edi, 3
006b3f2a test edi, edi
006b3f2c je 0x6b3f3b
006b3f2e nop
006b3f30 cmp dword ptr [ecx + eax*8], 1
006b3f34 je 0x6b3f6d
006b3f36 inc eax
006b3f37 cmp eax, edi
006b3f39 jb 0x6b3f30
006b3f3b mov eax, dword ptr [ebp - 0xe4]
006b3f41 mov dword ptr [ebp - 0x158], 1
006b3f4b mov dword ptr [ebp - 0x154], eax
006b3f51 cmp edx, dword ptr [ebp - 0xb0]
006b3f57 je 0x6b3f84
006b3f59 mov dword ptr [edx], 1
006b3f5f mov dword ptr [edx + 4], eax
006b3f62 add edx, 8
006b3f65 mov dword ptr [ebp - 0xb4], edx
006b3f6b jmp 0x6b3fa3
006b3f6d lea edi, [ecx + eax*8]
006b3f70 mov eax, dword ptr [ebp - 0xe4]
006b3f76 add dword ptr [edi + 4], eax
006b3f79 jns 0x6b3fa3
006b3f7b mov dword ptr [edi + 4], 0
006b3f82 jmp 0x6b3fa3
006b3f84 lea eax, [ebp - 0x158]
006b3f8a push eax
006b3f8b push edx
006b3f8c lea ecx, [ebp - 0xb8]
006b3f92 call 0x48d900
006b3f97 mov edx, dword ptr [ebp - 0xb4]
006b3f9d mov ecx, dword ptr [ebp - 0xb8]
006b3fa3 mov edi, edx
006b3fa5 xor eax, eax
006b3fa7 sub edi, ecx
006b3fa9 sar edi, 3
006b3fac test edi, edi
006b3fae je 0x6b3fbb
006b3fb0 cmp dword ptr [ecx + eax*8], 2
006b3fb4 je 0x6b3fef
006b3fb6 inc eax
006b3fb7 cmp eax, edi
006b3fb9 jb 0x6b3fb0
006b3fbb mov dword ptr [ebp - 0x150], 2
006b3fc5 mov dword ptr [ebp - 0x14c], 0xa
006b3fcf cmp edx, dword ptr [ebp - 0xb0]
006b3fd5 je 0x6b4000
006b3fd7 mov dword ptr [edx], 2
006b3fdd mov dword ptr [edx + 4], 0xa
006b3fe4 add edx, 8
006b3fe7 mov dword ptr [ebp - 0xb4], edx
006b3fed jmp 0x6b401f
006b3fef add dword ptr [ecx + eax*8 + 4], 0xa
006b3ff4 jns 0x6b401f
006b3ff6 mov dword ptr [ecx + eax*8 + 4], 0
006b3ffe jmp 0x6b401f
006b4000 lea eax, [ebp - 0x150]
006b4006 push eax
006b4007 push edx
006b4008 lea ecx, [ebp - 0xb8]
006b400e call 0x48d900
006b4013 mov edx, dword ptr [ebp - 0xb4]
006b4019 mov ecx, dword ptr [ebp - 0xb8]
006b401f mov edi, edx
006b4021 xor eax, eax
006b4023 sub edi, ecx
006b4025 sar edi, 3
006b4028 test edi, edi
006b402a je 0x6b403b
006b402c nop dword ptr [eax]
006b4030 cmp dword ptr [ecx + eax*8], 3
006b4034 je 0x6b406f
006b4036 inc eax
006b4037 cmp eax, edi
006b4039 jb 0x6b4030
006b403b mov dword ptr [ebp - 0x148], 3
006b4045 mov dword ptr [ebp - 0x144], 0x14
006b404f cmp edx, dword ptr [ebp - 0xb0]
006b4055 je 0x6b4080
006b4057 mov dword ptr [edx], 3
006b405d mov dword ptr [edx + 4], 0x14
006b4064 add edx, 8
006b4067 mov dword ptr [ebp - 0xb4], edx
006b406d jmp 0x6b409f
006b406f add dword ptr [ecx + eax*8 + 4], 0x14
006b4074 jns 0x6b409f
006b4076 mov dword ptr [ecx + eax*8 + 4], 0
006b407e jmp 0x6b409f
006b4080 lea eax, [ebp - 0x148]
006b4086 push eax
006b4087 push edx
006b4088 lea ecx, [ebp - 0xb8]
006b408e call 0x48d900
006b4093 mov edx, dword ptr [ebp - 0xb4]
006b4099 mov ecx, dword ptr [ebp - 0xb8]
006b409f mov edi, edx
006b40a1 xor eax, eax
006b40a3 sub edi, ecx
006b40a5 sar edi, 3
006b40a8 test edi, edi
006b40aa je 0x6b40bb
006b40ac nop dword ptr [eax]
006b40b0 cmp dword ptr [ecx + eax*8], 4
006b40b4 je 0x6b40ef
006b40b6 inc eax
006b40b7 cmp eax, edi
006b40b9 jb 0x6b40b0
006b40bb mov dword ptr [ebp - 0x140], 4
006b40c5 mov dword ptr [ebp - 0x13c], 5
006b40cf cmp edx, dword ptr [ebp - 0xb0]
006b40d5 je 0x6b4100
006b40d7 mov dword ptr [edx], 4
006b40dd mov dword ptr [edx + 4], 5
006b40e4 add edx, 8
006b40e7 mov dword ptr [ebp - 0xb4], edx
006b40ed jmp 0x6b411f
006b40ef add dword ptr [ecx + eax*8 + 4], 5
006b40f4 jns 0x6b411f
006b40f6 mov dword ptr [ecx + eax*8 + 4], 0
006b40fe jmp 0x6b411f
006b4100 lea eax, [ebp - 0x140]
006b4106 push eax
006b4107 push edx
006b4108 lea ecx, [ebp - 0xb8]
006b410e call 0x48d900
006b4113 mov edx, dword ptr [ebp - 0xb4]
006b4119 mov ecx, dword ptr [ebp - 0xb8]
006b411f mov edi, edx
006b4121 xor eax, eax
006b4123 sub edi, ecx
006b4125 sar edi, 3
006b4128 test edi, edi
006b412a je 0x6b413b
006b412c nop dword ptr [eax]
006b4130 cmp dword ptr [ecx + eax*8], 5
006b4134 je 0x6b416f
006b4136 inc eax
006b4137 cmp eax, edi
006b4139 jb 0x6b4130
006b413b mov dword ptr [ebp - 0x168], 5
006b4145 mov dword ptr [ebp - 0x164], 5
006b414f cmp edx, dword ptr [ebp - 0xb0]
006b4155 je 0x6b4180
006b4157 mov dword ptr [edx], 5
006b415d mov dword ptr [edx + 4], 5
006b4164 add edx, 8
006b4167 mov dword ptr [ebp - 0xb4], edx
006b416d jmp 0x6b419f
006b416f add dword ptr [ecx + eax*8 + 4], 5
006b4174 jns 0x6b419f
006b4176 mov dword ptr [ecx + eax*8 + 4], 0
006b417e jmp 0x6b419f
006b4180 lea eax, [ebp - 0x168]
006b4186 push eax
006b4187 push edx
006b4188 lea ecx, [ebp - 0xb8]
006b418e call 0x48d900
006b4193 mov edx, dword ptr [ebp - 0xb4]
006b4199 mov ecx, dword ptr [ebp - 0xb8]
006b419f mov edi, edx
006b41a1 xor eax, eax
006b41a3 sub edi, ecx
006b41a5 sar edi, 3
006b41a8 test edi, edi
006b41aa je 0x6b41bb
006b41ac nop dword ptr [eax]
006b41b0 cmp dword ptr [ecx + eax*8], 6
006b41b4 je 0x6b41ef
006b41b6 inc eax
006b41b7 cmp eax, edi
006b41b9 jb 0x6b41b0
006b41bb mov dword ptr [ebp - 0x108], 6
006b41c5 mov dword ptr [ebp - 0x104], 5
006b41cf cmp edx, dword ptr [ebp - 0xb0]
006b41d5 je 0x6b4200
006b41d7 mov dword ptr [edx], 6
006b41dd mov dword ptr [edx + 4], 5
006b41e4 add edx, 8
006b41e7 mov dword ptr [ebp - 0xb4], edx
006b41ed jmp 0x6b421f
006b41ef add dword ptr [ecx + eax*8 + 4], 5
006b41f4 jns 0x6b421f
006b41f6 mov dword ptr [ecx + eax*8 + 4], 0
006b41fe jmp 0x6b421f
006b4200 lea eax, [ebp - 0x108]
006b4206 push eax
006b4207 push edx
006b4208 lea ecx, [ebp - 0xb8]
006b420e call 0x48d900
006b4213 mov edx, dword ptr [ebp - 0xb4]
006b4219 mov ecx, dword ptr [ebp - 0xb8]
006b421f mov edi, edx
006b4221 xor eax, eax
006b4223 sub edi, ecx
006b4225 sar edi, 3
006b4228 test edi, edi
006b422a je 0x6b423b
006b422c nop dword ptr [eax]
006b4230 cmp dword ptr [ecx + eax*8], 7
006b4234 je 0x6b426f
006b4236 inc eax
006b4237 cmp eax, edi
006b4239 jb 0x6b4230
006b423b mov dword ptr [ebp - 0x110], 7
006b4245 mov dword ptr [ebp - 0x10c], 5
006b424f cmp edx, dword ptr [ebp - 0xb0]
006b4255 je 0x6b4280
006b4257 mov dword ptr [edx], 7
006b425d mov dword ptr [edx + 4], 5
006b4264 add edx, 8
006b4267 mov dword ptr [ebp - 0xb4], edx
006b426d jmp 0x6b429f
006b426f add dword ptr [ecx + eax*8 + 4], 5
006b4274 jns 0x6b429f
006b4276 mov dword ptr [ecx + eax*8 + 4], 0
006b427e jmp 0x6b429f
006b4280 lea eax, [ebp - 0x110]
006b4286 push eax
006b4287 push edx
006b4288 lea ecx, [ebp - 0xb8]
006b428e call 0x48d900
006b4293 mov edx, dword ptr [ebp - 0xb4]
006b4299 mov ecx, dword ptr [ebp - 0xb8]
006b429f mov edi, edx
006b42a1 xor eax, eax
006b42a3 sub edi, ecx
006b42a5 sar edi, 3
006b42a8 test edi, edi
006b42aa je 0x6b42bb
006b42ac nop dword ptr [eax]
006b42b0 cmp dword ptr [ecx + eax*8], 8
006b42b4 je 0x6b42f2
006b42b6 inc eax
006b42b7 cmp eax, edi
006b42b9 jb 0x6b42b0
006b42bb mov dword ptr [ebp - 0x118], 8
006b42c5 mov dword ptr [ebp - 0x114], 5
006b42cf cmp edx, dword ptr [ebp - 0xb0]
006b42d5 je 0x6b430a
006b42d7 mov dword ptr [edx], 8
006b42dd mov dword ptr [edx + 4], 5
006b42e4 add edx, 8
006b42e7 mov dword ptr [ebp - 0xb4], edx
006b42ed jmp 0x6b44d9
006b42f2 add dword ptr [ecx + eax*8 + 4], 5
006b42f7 jns 0x6b44d9
006b42fd mov dword ptr [ecx + eax*8 + 4], 0
006b4305 jmp 0x6b44d9
006b430a lea eax, [ebp - 0x118]
006b4310 jmp 0x6b44c6
006b4315 lea eax, [ebp - 0x120]
006b431b mov dword ptr [ebp - 0x120], 0
006b4325 push eax
006b4326 push 0
006b4328 mov dword ptr [ebp - 0x11c], 0x23
006b4332 call 0x48d900
006b4337 cmp dword ptr [ebp - 0xec], 0
006b433e mov ecx, 4
006b4343 mov edx, dword ptr [ebp - 0xb4]
006b4349 mov eax, 0x14
006b434e cmovne eax, ecx
006b4351 mov edi, edx
006b4353 mov ecx, dword ptr [ebp - 0xb8]
006b4359 sub edi, ecx
006b435b mov dword ptr [ebp - 0xe4], eax
006b4361 xor eax, eax
006b4363 sar edi, 3
006b4366 test edi, edi
006b4368 je 0x6b437b
006b436a nop word ptr [eax + eax]
006b4370 cmp dword ptr [ecx + eax*8], 1
006b4374 je 0x6b43ad
006b4376 inc eax
006b4377 cmp eax, edi
006b4379 jb 0x6b4370
006b437b mov eax, dword ptr [ebp - 0xe4]
006b4381 mov dword ptr [ebp - 0x128], 1
006b438b mov dword ptr [ebp - 0x124], eax
006b4391 cmp edx, dword ptr [ebp - 0xb0]
006b4397 je 0x6b43c4
006b4399 mov dword ptr [edx], 1
006b439f mov dword ptr [edx + 4], eax
006b43a2 add edx, 8
006b43a5 mov dword ptr [ebp - 0xb4], edx
006b43ab jmp 0x6b43e3
006b43ad lea edi, [ecx + eax*8]
006b43b0 mov eax, dword ptr [ebp - 0xe4]
006b43b6 add dword ptr [edi + 4], eax
006b43b9 jns 0x6b43e3
006b43bb mov dword ptr [edi + 4], 0
006b43c2 jmp 0x6b43e3
006b43c4 lea eax, [ebp - 0x128]
006b43ca push eax
006b43cb push edx
006b43cc lea ecx, [ebp - 0xb8]
006b43d2 call 0x48d900
006b43d7 mov edx, dword ptr [ebp - 0xb4]
006b43dd mov ecx, dword ptr [ebp - 0xb8]
006b43e3 mov edi, edx
006b43e5 xor eax, eax
006b43e7 sub edi, ecx
006b43e9 sar edi, 3
006b43ec test edi, edi
006b43ee je 0x6b43fb
006b43f0 cmp dword ptr [ecx + eax*8], 2
006b43f4 je 0x6b442f
006b43f6 inc eax
006b43f7 cmp eax, edi
006b43f9 jb 0x6b43f0
006b43fb mov dword ptr [ebp - 0x130], 2
006b4405 mov dword ptr [ebp - 0x12c], 0xf
006b440f cmp edx, dword ptr [ebp - 0xb0]
006b4415 je 0x6b4440
006b4417 mov dword ptr [edx], 2
006b441d mov dword ptr [edx + 4], 0xf
006b4424 add edx, 8
006b4427 mov dword ptr [ebp - 0xb4], edx
006b442d jmp 0x6b445f
006b442f add dword ptr [ecx + eax*8 + 4], 0xf
006b4434 jns 0x6b445f
006b4436 mov dword ptr [ecx + eax*8 + 4], 0
006b443e jmp 0x6b445f
006b4440 lea eax, [ebp - 0x130]
006b4446 push eax
006b4447 push edx
006b4448 lea ecx, [ebp - 0xb8]
006b444e call 0x48d900
006b4453 mov edx, dword ptr [ebp - 0xb4]
006b4459 mov ecx, dword ptr [ebp - 0xb8]
006b445f mov edi, edx
006b4461 xor eax, eax
006b4463 sub edi, ecx
006b4465 sar edi, 3
006b4468 test edi, edi
006b446a je 0x6b447b
006b446c nop dword ptr [eax]
006b4470 cmp dword ptr [ecx + eax*8], 3
006b4474 je 0x6b44af
006b4476 inc eax
006b4477 cmp eax, edi
006b4479 jb 0x6b4470
006b447b mov dword ptr [ebp - 0x138], 3
006b4485 mov dword ptr [ebp - 0x134], 0x1e
006b448f cmp edx, dword ptr [ebp - 0xb0]
006b4495 je 0x6b44c0
006b4497 mov dword ptr [edx], 3
006b449d mov dword ptr [edx + 4], 0x1e
006b44a4 add edx, 8
006b44a7 mov dword ptr [ebp - 0xb4], edx
006b44ad jmp 0x6b44d9
006b44af add dword ptr [ecx + eax*8 + 4], 0x1e
006b44b4 jns 0x6b44d9
006b44b6 mov dword ptr [ecx + eax*8 + 4], 0
006b44be jmp 0x6b44d9
006b44c0 lea eax, [ebp - 0x138]
006b44c6 push eax
006b44c7 push edx
006b44c8 lea ecx, [ebp - 0xb8]
006b44ce call 0x48d900
006b44d3 mov ecx, dword ptr [ebp - 0xb8]
006b44d9 cmp dword ptr [ebp - 0xa4], 0
006b44e0 jle 0x6b4651
006b44e6 mov ecx, esi
006b44e8 call 0x7a7e20
006b44ed movq xmm0, qword ptr [0xa08c44]
006b44f5 sub esp, 0x10
006b44f8 mov ecx, esp
006b44fa mov dword ptr [ecx], eax
006b44fc mov eax, dword ptr [0xa08c4c]
006b4501 movq qword ptr [ecx + 4], xmm0
006b4506 mov dword ptr [ecx + 0xc], eax
006b4509 lea ecx, [ebp - 0xb8]
006b450f call 0x489420
006b4514 cmp eax, 8
006b4517 ja 0x6b463e
006b451d jmp dword ptr [eax*4 + 0x6b488c]
006b4524 push 3
006b4526 mov ecx, esi
006b4528 call 0x7a7d50
006b452d lea edi, [eax + 1]
006b4530 test edi, edi
006b4532 jle 0x6b463e
006b4538 mov ecx, esi
006b453a call 0x7a7e20
006b453f push 0
006b4541 push eax
006b4542 push 0
006b4544 push 0x14
006b4546 push 5
006b4548 lea ecx, [ebp - 0xd8]
006b454e call 0x68f5d0
006b4553 sub edi, 1
006b4556 jne 0x6b4538
006b4558 jmp 0x6b463e
006b455d mov ecx, esi
006b455f call 0x7a7e20
006b4564 push 0
006b4566 push eax
006b4567 push 0
006b4569 push 0xa
006b456b jmp 0x6b4631
006b4570 mov ecx, esi
006b4572 call 0x7a7e20
006b4577 push 0
006b4579 push eax
006b457a push 0
006b457c push 0x1e
006b457e jmp 0x6b4631
006b4583 mov ecx, esi
006b4585 call 0x7a7e20
006b458a push 0
006b458c push eax
006b458d push 0
006b458f push 0x28
006b4591 jmp 0x6b4631
006b4596 mov ecx, esi
006b4598 call 0x7a7e20
006b459d push 0
006b459f push eax
006b45a0 push 0
006b45a2 push 0x46
006b45a4 jmp 0x6b4631
006b45a9 mov ecx, esi
006b45ab call 0x7a7e20
006b45b0 push 0
006b45b2 push eax
006b45b3 push 0
006b45b5 push 0x12c
006b45ba jmp 0x6b4631
006b45bc mov ecx, esi
006b45be call 0x7a7e20
006b45c3 push 1
006b45c5 push 0
006b45c7 push 1
006b45c9 mov edi, eax
006b45cb push 0
006b45cd push edi
006b45ce call 0x701da0
006b45d3 movq xmm0, qword ptr [0xa08c44]
006b45db mov ecx, dword ptr [0xa08c4c]
006b45e1 push 1
006b45e3 push 1
006b45e5 push 0
006b45e7 push eax
006b45e8 lea eax, [ebp - 0x24]
006b45eb mov dword ptr [ebp - 0x24], edi
006b45ee push eax
006b45ef movq qword ptr [ebp - 0x20], xmm0
006b45f4 mov dword ptr [ebp - 0x18], ecx
006b45f7 call 0x801c10
006b45fc mov ecx, esi
006b45fe mov edi, eax
006b4600 call 0x7a7e20
006b4605 push 0
006b4607 push eax
006b4608 push edi
006b4609 push 0x12c
006b460e jmp 0x6b4631
006b4610 mov ecx, esi
006b4612 call 0x7a7e20
006b4617 push 0
006b4619 push eax
006b461a push 0
006b461c push 0x15e
006b4621 jmp 0x6b4631
006b4623 mov ecx, esi
006b4625 call 0x7a7e20
006b462a push 0
006b462c push eax
006b462d push 0
006b462f push 0x5a
006b4631 push 5
006b4633 lea ecx, [ebp - 0xd8]
006b4639 call 0x68f5d0
006b463e sub dword ptr [ebp - 0xa4], 1
006b4645 jne 0x6b44e6
006b464b mov ecx, dword ptr [ebp - 0xb8]
006b4651 mov byte ptr [ebp - 4], 5
006b4655 test ecx, ecx
006b4657 je 0x6b470b
006b465d mov eax, dword ptr [ebp - 0xb0]
006b4663 sub eax, ecx
006b4665 sar eax, 3
006b4668 push eax
006b4669 push ecx
006b466a call 0x421f90
006b466f mov dword ptr [ebp - 0xb8], 0
006b4679 mov dword ptr [ebp - 0xb4], 0
006b4683 mov dword ptr [ebp - 0xb0], 0
006b468d jmp 0x6b470b
006b468f mov ecx, esi
006b4691 call 0x7a7e20
006b4696 push 0
006b4698 push eax
006b4699 push 0
006b469b push 0x46
006b469d push 5
006b469f lea ecx, [ebp - 0xd8]
006b46a5 call 0x68f5d0
006b46aa jmp 0x6b4710
006b46ac mov ecx, esi
006b46ae call 0x7a7e20
006b46b3 push 0
006b46b5 push eax
006b46b6 push 0
006b46b8 push 0x12c
006b46bd push 5
006b46bf lea ecx, [ebp - 0xd8]
006b46c5 call 0x68f5d0
006b46ca jmp 0x6b4710
006b46cc mov ecx, esi
006b46ce call 0x7a7e20
006b46d3 push 0
006b46d5 push dword ptr [ebp - 0xe8]
006b46db mov ecx, esi
006b46dd mov edi, eax
006b46df call 0x7a7e20
006b46e4 mov ecx, dword ptr [0xbfd65c]
006b46ea push eax
006b46eb push 8
006b46ed add ecx, 0x1a5cc
006b46f3 call 0x701230
006b46f8 push 0
006b46fa push edi
006b46fb push eax
006b46fc push 0x64
006b46fe push 5
006b4700 lea ecx, [ebp - 0xd8]
006b4706 call 0x68f5d0
006b470b mov edi, 4
006b4710 mov eax, dword ptr [ebp - 0xe0]
006b4716 inc eax
006b4717 mov dword ptr [ebp - 0xe0], eax
006b471d cmp eax, dword ptr [ebp - 0xa8]
006b4723 jl 0x6b3bc2
006b4729 mov byte ptr [ebp - 4], 0
006b472d mov ecx, dword ptr [ebp - 0xa0]
006b4733 test ecx, ecx
006b4735 je 0x6b47d9
006b473b mov eax, dword ptr [ebp - 0x98]
006b4741 sub eax, ecx
006b4743 sar eax, 3
006b4746 push eax
006b4747 push ecx
006b4748 call 0x421f90
006b474d jmp 0x6b47d9
006b4752 mov ecx, esi
006b4754 call 0x7a7e20
006b4759 push 0
006b475b push dword ptr [ebp - 0xe8]
006b4761 mov ecx, esi
006b4763 mov edi, eax
006b4765 call 0x7a7e20
006b476a mov ecx, dword ptr [0xbfd65c]
006b4770 push eax
006b4771 push 0
006b4773 add ecx, 0x1a5cc
006b4779 call 0x701230
006b477e push 0
006b4780 push edi
006b4781 push eax
006b4782 push 0x64
006b4784 push 5
006b4786 lea ecx, [ebp - 0xd8]
006b478c call 0x68f5d0
006b4791 cmp dword ptr [ebp - 0xa8], 0x39
006b4798 jne 0x6b47d9
006b479a mov ecx, esi
006b479c call 0x7a7e20
006b47a1 push 0
006b47a3 push dword ptr [ebp - 0xe8]
006b47a9 mov ecx, esi
006b47ab mov edi, eax
006b47ad call 0x7a7e20
006b47b2 push eax
006b47b3 push 0
006b47b5 mov ecx, dword ptr [0xbfd65c]
006b47bb add ecx, 0x1a5cc
006b47c1 call 0x701230
006b47c6 push 0
006b47c8 push edi
006b47c9 push eax
006b47ca push 0x64
006b47cc push 5
006b47ce lea ecx, [ebp - 0xd8]
006b47d4 call 0x68f5d0
