008dc6e0 push ebp
008dc6e1 mov ebp, esp
008dc6e3 push -1
008dc6e5 push 0x9ffb11
008dc6ea mov eax, dword ptr fs:[0]
008dc6f0 push eax
008dc6f1 sub esp, 0x64
008dc6f4 mov eax, dword ptr [0xbaa3b4]
008dc6f9 xor eax, ebp
008dc6fb mov dword ptr [ebp - 0x10], eax
008dc6fe push ebx
008dc6ff push esi
008dc700 push edi
008dc701 push eax
008dc702 lea eax, [ebp - 0xc]
008dc705 mov dword ptr fs:[0], eax
008dc70b mov ebx, ecx
008dc70d mov dword ptr [ebp - 0x1c], ebx
008dc710 mov eax, dword ptr [ebx + 8]
008dc713 cmp eax, 1
008dc716 jne 0x8dd93d
008dc71c mov esi, dword ptr [ebx + 0x14]
008dc71f movq xmm0, qword ptr [0xa08c44]
008dc727 mov eax, dword ptr [0xa08c4c]
008dc72c movq qword ptr [ebp - 0x38], xmm0
008dc731 mov dword ptr [ebp - 0x2c], eax
008dc734 mov dword ptr [ebp - 0x30], eax
008dc737 test esi, esi
008dc739 jne 0x8dc74b
008dc73b push 0xb4d6c4
008dc740 push 3
008dc742 call 0x95e330
008dc747 add esp, 8
008dc74a int3
008dc74b mov ecx, dword ptr [ebp - 0x38]
008dc74e mov edx, esi
008dc750 shr edx, cl
008dc752 mov ecx, dword ptr [ebp - 0x34]
008dc755 xor edx, esi
008dc757 mov eax, edx
008dc759 shl eax, cl
008dc75b mov ecx, dword ptr [ebp - 0x2c]
008dc75e xor eax, edx
008dc760 mov edi, eax
008dc762 shr edi, cl
008dc764 xor edi, eax
008dc766 mov eax, edi
008dc768 mov dword ptr [ebp - 0x3c], edi
008dc76b and eax, 1
008dc76e jne 0x8dd059
008dc774 mov esi, dword ptr [0xbfd680]
008dc77a lea ecx, [ebp - 0x18]
008dc77d mov dword ptr [ebp - 0x18], 0x10c
008dc784 call 0x8b1340
008dc789 sub esp, 8
008dc78c mov dword ptr [esp + 4], 0
008dc794 mov dword ptr [esp], 0x3f800000
008dc79b push 0
008dc79d push 2
008dc79f push ecx
008dc7a0 mov dword ptr [esp], 0x3f800000
008dc7a7 lea ecx, [esi + 0x29de0]
008dc7ad push dword ptr [ebp - 0x18]
008dc7b0 call 0x888de0
008dc7b5 mov ecx, dword ptr [0xbfd65c]
008dc7bb mov eax, dword ptr [ebx + 0x24]
008dc7be cdq
008dc7bf movss xmm2, dword ptr [0xb6aa3c]
008dc7c7 mov ecx, dword ptr [ecx + 0x18190]
008dc7cd push 0
008dc7cf push 1
008dc7d1 push ecx
008dc7d2 idiv dword ptr [ecx + 0xc]
008dc7d5 mov dword ptr [esp], 0
008dc7dc movd xmm0, eax
008dc7e0 lea eax, [ebp - 0x20]
008dc7e3 movd xmm1, edx
008dc7e7 cvtdq2ps xmm1, xmm1
008dc7ea push eax
008dc7eb lea eax, [ebp - 0x28]
008dc7ee push eax
008dc7ef cvtdq2ps xmm0, xmm0
008dc7f2 mulss xmm1, xmm2
008dc7f6 mulss xmm0, xmm2
008dc7fa addss xmm1, xmm2
008dc7fe addss xmm0, dword ptr [0xb6ab20]
008dc806 movss dword ptr [ebp - 0x20], xmm1
008dc80b movss dword ptr [ebp - 0x1c], xmm0
008dc810 call 0x7cf240
008dc815 test edi, edi
008dc817 jne 0x8dc829
008dc819 push 0xb4d6c4
008dc81e push 3
008dc820 call 0x95e330
008dc825 add esp, 8
008dc828 int3
008dc829 mov ecx, dword ptr [ebp - 0x38]
008dc82c mov eax, edi
008dc82e shr eax, cl
008dc830 mov ecx, dword ptr [ebp - 0x34]
008dc833 xor eax, edi
008dc835 mov edx, eax
008dc837 shl edx, cl
008dc839 mov ecx, dword ptr [ebp - 0x2c]
008dc83c xor edx, eax
008dc83e mov esi, edx
008dc840 mov eax, 0x51eb851f
008dc845 shr esi, cl
008dc847 xor esi, edx
008dc849 mul esi
008dc84b mov dword ptr [ebp - 0x3c], esi
008dc84e shr edx, 5
008dc851 imul eax, edx, 0x64
008dc854 sub esi, eax
008dc856 cmp esi, 5
008dc859 jge 0x8dc8a0
008dc85b mov ecx, dword ptr [0xbfd65c]
008dc861 call 0x718620
008dc866 test al, al
008dc868 je 0x8dc8a9
008dc86a mov eax, dword ptr [0xbfd65c]
008dc86f push 0
008dc871 push ecx
008dc872 lea ecx, [ebp - 0x3c]
008dc875 mov esi, dword ptr [eax + 0x18190]
008dc87b call 0x7a7e20
008dc880 add esp, 4
008dc883 mov ecx, esi
008dc885 push eax
008dc886 push 0
008dc888 push 0x11
008dc88a lea eax, [ebp - 0x28]
008dc88d push eax
008dc88e call 0x7ce950
008dc893 push eax
008dc894 mov ecx, esi
008dc896 call 0x7aa9b0
008dc89b jmp 0x8dda2f
008dc8a0 cmp esi, 0xa
008dc8a3 jge 0x8dc9a3
008dc8a9 lea ecx, [ebp - 0x3c]
008dc8ac call 0x7a7e20
008dc8b1 mov ecx, dword ptr [0xbfd65c]
008dc8b7 mov dword ptr [ebp - 0x18], eax
008dc8ba lea eax, [ebp - 0x28]
008dc8bd push eax
008dc8be mov ebx, dword ptr [ecx + 0x18190]
008dc8c4 mov ecx, ebx
008dc8c6 call 0x7ce950
008dc8cb mov edi, eax
008dc8cd test edi, edi
008dc8cf js 0x8dc8d9
008dc8d1 cmp edi, 0x1c0
008dc8d7 jl 0x8dc8e8
008dc8d9 push 0xb4d8a0
008dc8de push 3
008dc8e0 call 0x95e330
008dc8e5 add esp, 8
008dc8e8 cmp dword ptr [ebx + edi*4 + 0x76c], 0x384
008dc8f3 jg 0x8dda2f
008dc8f9 push 0x174
008dc8fe call 0x9eacf8
008dc903 mov esi, eax
008dc905 add esp, 4
008dc908 mov dword ptr [ebp - 0x1c], esi
008dc90b mov ecx, esi
008dc90d mov dword ptr [ebp - 4], 6
008dc914 call 0x6dad90
008dc919 mov dword ptr [esi], 0xb49fb4
008dc91f mov dword ptr [esi + 0x158], 0
008dc929 mov dword ptr [esi + 0x168], 0
008dc933 mov dword ptr [esi + 0x16c], 0xf
008dc93d mov byte ptr [esi + 0x158], 0
008dc944 mov dword ptr [ebp - 4], 0xffffffff
008dc94b mov dword ptr [esi + 4], 0xe
008dc952 mov dword ptr [esi + 0x24], edi
008dc955 mov ecx, dword ptr [ebx + edi*4 + 0x24]
008dc959 test ecx, ecx
008dc95b je 0x8dc963
008dc95d mov eax, dword ptr [ecx]
008dc95f push 1
008dc961 call dword ptr [eax]
008dc963 mov eax, dword ptr [ebp - 0x18]
008dc966 mov ecx, esi
008dc968 mov dword ptr [ebx + edi*4 + 0x24], esi
008dc96c mov dword ptr [esi + 0x14], eax
008dc96f mov eax, dword ptr [esi]
008dc971 mov dword ptr [esi + 8], 3
008dc978 mov dword ptr [esi + 0x18], 0
008dc97f mov dword ptr [esi + 0x3c], 0
008dc986 call dword ptr [eax + 0x28]
008dc989 mov eax, dword ptr [0xbfd65c]
008dc98e inc dword ptr [esi + 0x10]
008dc991 mov byte ptr [esi + 0x1c], 1
008dc995 mov eax, dword ptr [eax + 0x1a30dc]
008dc99b mov dword ptr [esi + 0x28], eax
008dc99e jmp 0x8dda2f
008dc9a3 cmp esi, 0xb
008dc9a6 jge 0x8dcaa6
008dc9ac lea ecx, [ebp - 0x3c]
008dc9af call 0x7a7e20
008dc9b4 mov ecx, dword ptr [0xbfd65c]
008dc9ba mov dword ptr [ebp - 0x18], eax
008dc9bd lea eax, [ebp - 0x28]
008dc9c0 push eax
008dc9c1 mov ebx, dword ptr [ecx + 0x18190]
008dc9c7 mov ecx, ebx
008dc9c9 call 0x7ce950
008dc9ce mov edi, eax
008dc9d0 test edi, edi
008dc9d2 js 0x8dc9dc
008dc9d4 cmp edi, 0x1c0
008dc9da jl 0x8dc9eb
008dc9dc push 0xb4d8a0
008dc9e1 push 3
008dc9e3 call 0x95e330
008dc9e8 add esp, 8
008dc9eb cmp dword ptr [ebx + edi*4 + 0x76c], 0x384
008dc9f6 jg 0x8dda2f
008dc9fc push 0x174
008dca01 call 0x9eacf8
008dca06 mov esi, eax
008dca08 add esp, 4
008dca0b mov dword ptr [ebp - 0x1c], esi
008dca0e mov ecx, esi
008dca10 mov dword ptr [ebp - 4], 0x1c
008dca17 call 0x6dad90
008dca1c mov dword ptr [esi], 0xb49fb4
008dca22 mov dword ptr [esi + 0x158], 0
008dca2c mov dword ptr [esi + 0x168], 0
008dca36 mov dword ptr [esi + 0x16c], 0xf
008dca40 mov byte ptr [esi + 0x158], 0
008dca47 mov dword ptr [ebp - 4], 0xffffffff
008dca4e mov dword ptr [esi + 4], 0xe
008dca55 mov dword ptr [esi + 0x24], edi
008dca58 mov ecx, dword ptr [ebx + edi*4 + 0x24]
008dca5c test ecx, ecx
008dca5e je 0x8dca66
008dca60 mov eax, dword ptr [ecx]
008dca62 push 1
008dca64 call dword ptr [eax]
008dca66 mov eax, dword ptr [ebp - 0x18]
008dca69 mov ecx, esi
008dca6b mov dword ptr [ebx + edi*4 + 0x24], esi
008dca6f mov dword ptr [esi + 0x14], eax
008dca72 mov eax, dword ptr [esi]
008dca74 mov dword ptr [esi + 8], 0
008dca7b mov dword ptr [esi + 0x18], 0
008dca82 mov dword ptr [esi + 0x3c], 0
008dca89 call dword ptr [eax + 0x28]
008dca8c mov eax, dword ptr [0xbfd65c]
008dca91 inc dword ptr [esi + 0x10]
008dca94 mov byte ptr [esi + 0x1c], 1
008dca98 mov eax, dword ptr [eax + 0x1a30dc]
008dca9e mov dword ptr [esi + 0x28], eax
008dcaa1 jmp 0x8dda2f
008dcaa6 cmp esi, 0xc
008dcaa9 jge 0x8dcad5
008dcaab lea ecx, [ebp - 0x3c]
008dcaae call 0x7a7e20
008dcab3 mov ecx, dword ptr [0xbfd65c]
008dcab9 push eax
008dcaba push 0
008dcabc push 0
008dcabe push 0xc02fec
008dcac3 lea eax, [ebp - 0x28]
008dcac6 push eax
008dcac7 push 0x64
008dcac9 push 5
008dcacb call 0x422e20
008dcad0 jmp 0x8dda2f
008dcad5 cmp esi, 0x1e
008dcad8 jge 0x8dcbc3
008dcade push 3
008dcae0 lea ecx, [ebp - 0x3c]
008dcae3 call 0x7a7d50
008dcae8 lea edi, [eax + 1]
008dcaeb test edi, edi
008dcaed jle 0x8dda2f
008dcaf3 mov esi, dword ptr [ebp - 0x3c]
008dcaf6 mov ecx, dword ptr [0xbfd65c]
008dcafc mov eax, dword ptr [ebx + 0x24]
008dcaff cdq
008dcb00 movss xmm1, dword ptr [0xb6aa3c]
008dcb08 mov ecx, dword ptr [ecx + 0x18190]
008dcb0e push 0
008dcb10 push 1
008dcb12 push ecx
008dcb13 idiv dword ptr [ecx + 0xc]
008dcb16 mov dword ptr [esp], 0
008dcb1d movd xmm0, edx
008dcb21 cvtdq2ps xmm0, xmm0
008dcb24 mulss xmm0, xmm1
008dcb28 addss xmm0, xmm1
008dcb2c movss dword ptr [ebp - 0x20], xmm0
008dcb31 movd xmm0, eax
008dcb35 lea eax, [ebp - 0x20]
008dcb38 cvtdq2ps xmm0, xmm0
008dcb3b push eax
008dcb3c lea eax, [ebp - 0x4c]
008dcb3f push eax
008dcb40 mulss xmm0, xmm1
008dcb44 addss xmm0, dword ptr [0xb6ab20]
008dcb4c movss dword ptr [ebp - 0x1c], xmm0
008dcb51 call 0x7cf240
008dcb56 movss xmm0, dword ptr [eax]
008dcb5a movss dword ptr [ebp - 0x28], xmm0
008dcb5f movss xmm0, dword ptr [eax + 4]
008dcb64 movss dword ptr [ebp - 0x24], xmm0
008dcb69 test esi, esi
008dcb6b jne 0x8dcb7d
008dcb6d push 0xb4d6c4
008dcb72 push 3
008dcb74 call 0x95e330
008dcb79 add esp, 8
008dcb7c int3
008dcb7d mov ecx, dword ptr [ebp - 0x38]
008dcb80 mov eax, esi
008dcb82 shr eax, cl
008dcb84 mov ecx, dword ptr [ebp - 0x34]
008dcb87 xor eax, esi
008dcb89 mov edx, eax
008dcb8b shl edx, cl
008dcb8d mov ecx, dword ptr [ebp - 0x30]
008dcb90 xor edx, eax
008dcb92 mov esi, edx
008dcb94 lea eax, [ebp - 0x28]
008dcb97 shr esi, cl
008dcb99 mov ecx, dword ptr [0xbfd65c]
008dcb9f xor esi, edx
008dcba1 push esi
008dcba2 push 0
008dcba4 push 0
008dcba6 push 0xc02fec
008dcbab push eax
008dcbac push 0x14
008dcbae push 5
008dcbb0 call 0x422e20
008dcbb5 sub edi, 1
008dcbb8 jne 0x8dcaf6
008dcbbe jmp 0x8dda2f
008dcbc3 cmp esi, 0x32
008dcbc6 jge 0x8dcc87
008dcbcc push 2
008dcbce lea ecx, [ebp - 0x3c]
008dcbd1 call 0x7a7d50
008dcbd6 lea esi, [eax + 1]
008dcbd9 test esi, esi
008dcbdb jle 0x8dda2f
008dcbe1 mov ecx, dword ptr [0xbfd65c]
008dcbe7 mov eax, dword ptr [ebx + 0x24]
008dcbea cdq
008dcbeb movss xmm1, dword ptr [0xb6aa3c]
008dcbf3 mov ecx, dword ptr [ecx + 0x18190]
008dcbf9 push 0
008dcbfb push 1
008dcbfd push ecx
008dcbfe idiv dword ptr [ecx + 0xc]
008dcc01 mov dword ptr [esp], 0
008dcc08 movd xmm0, edx
008dcc0c cvtdq2ps xmm0, xmm0
008dcc0f mulss xmm0, xmm1
008dcc13 addss xmm0, xmm1
008dcc17 movss dword ptr [ebp - 0x20], xmm0
008dcc1c movd xmm0, eax
008dcc20 lea eax, [ebp - 0x20]
008dcc23 cvtdq2ps xmm0, xmm0
008dcc26 push eax
008dcc27 lea eax, [ebp - 0x4c]
008dcc2a push eax
008dcc2b mulss xmm0, xmm1
008dcc2f addss xmm0, dword ptr [0xb6ab20]
008dcc37 movss dword ptr [ebp - 0x1c], xmm0
008dcc3c call 0x7cf240
008dcc41 lea ecx, [ebp - 0x3c]
008dcc44 movss xmm0, dword ptr [eax]
008dcc48 movss dword ptr [ebp - 0x28], xmm0
008dcc4d movss xmm0, dword ptr [eax + 4]
008dcc52 movss dword ptr [ebp - 0x24], xmm0
008dcc57 call 0x7a7e20
008dcc5c mov ecx, dword ptr [0xbfd65c]
008dcc62 push eax
008dcc63 push 0
008dcc65 push 0
008dcc67 push 0xc02fec
008dcc6c lea eax, [ebp - 0x28]
008dcc6f push eax
008dcc70 push 0xa
008dcc72 push 5
008dcc74 call 0x422e20
008dcc79 sub esi, 1
008dcc7c jne 0x8dcbe1
008dcc82 jmp 0x8dda2f
008dcc87 cmp esi, 0x46
008dcc8a jge 0x8dcd4b
008dcc90 push 2
008dcc92 lea ecx, [ebp - 0x3c]
008dcc95 call 0x7a7d50
008dcc9a lea esi, [eax + 1]
008dcc9d test esi, esi
008dcc9f jle 0x8dda2f
008dcca5 mov ecx, dword ptr [0xbfd65c]
008dccab mov eax, dword ptr [ebx + 0x24]
008dccae cdq
008dccaf movss xmm1, dword ptr [0xb6aa3c]
008dccb7 mov ecx, dword ptr [ecx + 0x18190]
008dccbd push 0
008dccbf push 1
008dccc1 push ecx
008dccc2 idiv dword ptr [ecx + 0xc]
008dccc5 mov dword ptr [esp], 0
008dcccc movd xmm0, edx
008dccd0 cvtdq2ps xmm0, xmm0
008dccd3 mulss xmm0, xmm1
008dccd7 addss xmm0, xmm1
008dccdb movss dword ptr [ebp - 0x20], xmm0
008dcce0 movd xmm0, eax
008dcce4 lea eax, [ebp - 0x20]
008dcce7 cvtdq2ps xmm0, xmm0
008dccea push eax
008dcceb lea eax, [ebp - 0x4c]
008dccee push eax
008dccef mulss xmm0, xmm1
008dccf3 addss xmm0, dword ptr [0xb6ab20]
008dccfb movss dword ptr [ebp - 0x1c], xmm0
008dcd00 call 0x7cf240
008dcd05 lea ecx, [ebp - 0x3c]
008dcd08 movss xmm0, dword ptr [eax]
008dcd0c movss dword ptr [ebp - 0x28], xmm0
008dcd11 movss xmm0, dword ptr [eax + 4]
008dcd16 movss dword ptr [ebp - 0x24], xmm0
008dcd1b call 0x7a7e20
008dcd20 mov ecx, dword ptr [0xbfd65c]
008dcd26 push eax
008dcd27 push 0
008dcd29 push 0
008dcd2b push 0xc02fec
008dcd30 lea eax, [ebp - 0x28]
008dcd33 push eax
008dcd34 push 0x28
008dcd36 push 5
008dcd38 call 0x422e20
008dcd3d sub esi, 1
008dcd40 jne 0x8dcca5
008dcd46 jmp 0x8dda2f
008dcd4b cmp esi, 0x50
008dcd4e jge 0x8dcd8e
008dcd50 lea ecx, [ebp - 0x3c]
008dcd53 call 0x7a7e20
008dcd58 push eax
008dcd59 push 0
008dcd5b push 0
008dcd5d push 0xc02fec
008dcd62 lea eax, [ebp - 0x28]
008dcd65 push eax
008dcd66 push ecx
008dcd67 push 4
008dcd69 lea ecx, [ebp - 0x3c]
008dcd6c call 0x7a7d50
008dcd71 mov ecx, dword ptr [0xbfd65c]
008dcd77 add esp, 4
008dcd7a mov eax, dword ptr [eax*4 + 0xb596c8]
008dcd81 push eax
008dcd82 push 5
008dcd84 call 0x422e20
008dcd89 jmp 0x8dda2f
008dcd8e cmp esi, 0x55
008dcd91 jge 0x8dcee9
008dcd97 movss xmm0, dword ptr [ebp - 0x28]
008dcd9c xorps xmm1, xmm1
008dcd9f addss xmm0, dword ptr [0xb6aa3c]
008dcda7 mov eax, dword ptr [0xbfd65c]
008dcdac mov esi, dword ptr [eax + 0x18190]
008dcdb2 mov ecx, esi
008dcdb4 movss dword ptr [ebp - 0x20], xmm0
008dcdb9 movss xmm0, dword ptr [ebp - 0x24]
008dcdbe addss xmm0, xmm1
008dcdc2 movss dword ptr [ebp - 0x1c], xmm0
008dcdc7 push dword ptr [ebp - 0x1c]
008dcdca movss dword ptr [ebp - 0x18], xmm0
008dcdcf push dword ptr [ebp - 0x20]
008dcdd2 call 0x7aee40
008dcdd7 test eax, eax
008dcdd9 je 0x8dce08
008dcddb movss xmm0, dword ptr [ebp - 0x28]
008dcde0 mov ecx, esi
008dcde2 subss xmm0, dword ptr [0xb6aa3c]
008dcdea movss dword ptr [ebp - 0x20], xmm0
008dcdef movss xmm0, dword ptr [ebp - 0x18]
008dcdf4 movss dword ptr [ebp - 0x1c], xmm0
008dcdf9 push dword ptr [ebp - 0x1c]
008dcdfc push dword ptr [ebp - 0x20]
008dcdff call 0x7aee40
008dce04 test eax, eax
008dce06 jne 0x8dce6e
008dce08 movss xmm0, dword ptr [ebp - 0x28]
008dce0d xorps xmm1, xmm1
008dce10 addss xmm0, xmm1
008dce14 mov ecx, esi
008dce16 movss dword ptr [ebp - 0x20], xmm0
008dce1b movss dword ptr [ebp - 0x18], xmm0
008dce20 movss xmm0, dword ptr [ebp - 0x24]
008dce25 addss xmm0, dword ptr [0xb6aa3c]
008dce2d movss dword ptr [ebp - 0x1c], xmm0
008dce32 push dword ptr [ebp - 0x1c]
008dce35 push dword ptr [ebp - 0x20]
008dce38 call 0x7aee40
008dce3d test eax, eax
008dce3f je 0x8dceaa
008dce41 movss xmm0, dword ptr [ebp - 0x18]
008dce46 mov ecx, esi
008dce48 movss dword ptr [ebp - 0x20], xmm0
008dce4d movss xmm0, dword ptr [ebp - 0x24]
008dce52 subss xmm0, dword ptr [0xb6aa3c]
008dce5a movss dword ptr [ebp - 0x1c], xmm0
008dce5f push dword ptr [ebp - 0x1c]
008dce62 push dword ptr [ebp - 0x20]
008dce65 call 0x7aee40
008dce6a test eax, eax
008dce6c je 0x8dceaa
008dce6e push 0
008dce70 push 1
008dce72 sub esp, 8
008dce75 lea eax, [ebp - 0x4c]
008dce78 mov ecx, esi
008dce7a mov dword ptr [esp + 4], 0
008dce82 push eax
008dce83 call 0x7ce9c0
008dce88 add esp, 4
008dce8b mov ecx, esi
008dce8d push eax
008dce8e lea eax, [ebp - 0x20]
008dce91 push eax
008dce92 call 0x7cf240
008dce97 movss xmm0, dword ptr [eax]
008dce9b movss dword ptr [ebp - 0x28], xmm0
008dcea0 movss xmm0, dword ptr [eax + 4]
008dcea5 movss dword ptr [ebp - 0x24], xmm0
008dceaa lea ecx, [ebp - 0x3c]
008dcead call 0x7a7e20
008dceb2 push eax
008dceb3 push 0
008dceb5 push 0
008dceb7 push 0xc02fec
008dcebc lea eax, [ebp - 0x28]
008dcebf push eax
008dcec0 push ecx
008dcec1 push 2
008dcec3 lea ecx, [ebp - 0x3c]
008dcec6 call 0x7a7d50
008dcecb mov ecx, dword ptr [0xbfd65c]
008dced1 add esp, 4
008dced4 neg eax
008dced6 sbb eax, eax
008dced8 and eax, 2
008dcedb inc eax
008dcedc push eax
008dcedd push 6
008dcedf call 0x422e20
008dcee4 jmp 0x8dda2f
008dcee9 cmp esi, 0x5a
008dceec jge 0x8dd02f
008dcef2 movss xmm0, dword ptr [ebp - 0x28]
008dcef7 xorps xmm1, xmm1
008dcefa addss xmm0, dword ptr [0xb6aa3c]
008dcf02 mov eax, dword ptr [0xbfd65c]
008dcf07 mov esi, dword ptr [eax + 0x18190]
008dcf0d mov ecx, esi
008dcf0f movss dword ptr [ebp - 0x20], xmm0
008dcf14 movss xmm0, dword ptr [ebp - 0x24]
008dcf19 addss xmm0, xmm1
008dcf1d movss dword ptr [ebp - 0x1c], xmm0
008dcf22 push dword ptr [ebp - 0x1c]
008dcf25 movss dword ptr [ebp - 0x18], xmm0
008dcf2a push dword ptr [ebp - 0x20]
008dcf2d call 0x7aee40
008dcf32 test eax, eax
008dcf34 je 0x8dcf63
008dcf36 movss xmm0, dword ptr [ebp - 0x28]
008dcf3b mov ecx, esi
008dcf3d subss xmm0, dword ptr [0xb6aa3c]
008dcf45 movss dword ptr [ebp - 0x20], xmm0
008dcf4a movss xmm0, dword ptr [ebp - 0x18]
008dcf4f movss dword ptr [ebp - 0x1c], xmm0
008dcf54 push dword ptr [ebp - 0x1c]
008dcf57 push dword ptr [ebp - 0x20]
008dcf5a call 0x7aee40
008dcf5f test eax, eax
008dcf61 jne 0x8dcfc9
008dcf63 movss xmm0, dword ptr [ebp - 0x28]
008dcf68 xorps xmm1, xmm1
008dcf6b addss xmm0, xmm1
008dcf6f mov ecx, esi
008dcf71 movss dword ptr [ebp - 0x20], xmm0
008dcf76 movss dword ptr [ebp - 0x18], xmm0
008dcf7b movss xmm0, dword ptr [ebp - 0x24]
008dcf80 addss xmm0, dword ptr [0xb6aa3c]
008dcf88 movss dword ptr [ebp - 0x1c], xmm0
008dcf8d push dword ptr [ebp - 0x1c]
008dcf90 push dword ptr [ebp - 0x20]
008dcf93 call 0x7aee40
008dcf98 test eax, eax
008dcf9a je 0x8dd005
008dcf9c movss xmm0, dword ptr [ebp - 0x18]
008dcfa1 mov ecx, esi
008dcfa3 movss dword ptr [ebp - 0x20], xmm0
008dcfa8 movss xmm0, dword ptr [ebp - 0x24]
008dcfad subss xmm0, dword ptr [0xb6aa3c]
008dcfb5 movss dword ptr [ebp - 0x1c], xmm0
008dcfba push dword ptr [ebp - 0x1c]
008dcfbd push dword ptr [ebp - 0x20]
008dcfc0 call 0x7aee40
008dcfc5 test eax, eax
008dcfc7 je 0x8dd005
008dcfc9 push 0
008dcfcb push 1
008dcfcd sub esp, 8
008dcfd0 lea eax, [ebp - 0x4c]
008dcfd3 mov ecx, esi
008dcfd5 mov dword ptr [esp + 4], 0
008dcfdd push eax
008dcfde call 0x7ce9c0
008dcfe3 add esp, 4
008dcfe6 mov ecx, esi
008dcfe8 push eax
008dcfe9 lea eax, [ebp - 0x20]
008dcfec push eax
008dcfed call 0x7cf240
008dcff2 movss xmm0, dword ptr [eax]
008dcff6 movss dword ptr [ebp - 0x28], xmm0
008dcffb movss xmm0, dword ptr [eax + 4]
008dd000 movss dword ptr [ebp - 0x24], xmm0
008dd005 lea ecx, [ebp - 0x3c]
008dd008 call 0x7a7e20
008dd00d mov ecx, dword ptr [0xbfd65c]
008dd013 push eax
008dd014 push 0
008dd016 push 0
008dd018 push 0xc02fec
008dd01d lea eax, [ebp - 0x28]
008dd020 push eax
008dd021 push 8
008dd023 push 6
008dd025 call 0x422e20
008dd02a jmp 0x8dda2f
008dd02f lea ecx, [ebp - 0x3c]
008dd032 call 0x7a7e20
008dd037 mov ecx, dword ptr [0xbfd65c]
008dd03d push eax
008dd03e push 0
008dd040 push 0
008dd042 push 0xc02fec
008dd047 lea eax, [ebp - 0x28]
008dd04a push eax
008dd04b push 3
008dd04d push 4
008dd04f call 0x422e20
008dd054 jmp 0x8dda2f
008dd059 cmp dword ptr [ebx + 0xc], 4
008dd05d je 0x8dd0a0
008dd05f mov esi, dword ptr [0xbfd680]
008dd065 lea ecx, [ebp - 0x18]
008dd068 mov dword ptr [ebp - 0x18], 0x10b
008dd06f call 0x8b1340
008dd074 sub esp, 8
008dd077 mov dword ptr [esp + 4], 0
008dd07f mov dword ptr [esp], 0x3f800000
008dd086 push 0
008dd088 push 2
008dd08a push ecx
008dd08b mov dword ptr [esp], 0x3f800000
008dd092 lea ecx, [esi + 0x29de0]
008dd098 push dword ptr [ebp - 0x18]
008dd09b call 0x888de0
008dd0a0 mov eax, dword ptr [0xbfd65c]
008dd0a5 push 3
008dd0a7 mov eax, dword ptr [eax + 0x18190]
008dd0ad mov ecx, dword ptr [eax + 0x12c4]
008dd0b3 mov eax, dword ptr [eax + 0x12c0]
008dd0b9 add eax, ecx
008dd0bb xor ecx, ecx
008dd0bd test eax, eax
008dd0bf mov dword ptr [ebp - 0x24], eax
008dd0c2 mov dword ptr [ebp - 0x24], 0
008dd0c9 cmovg ecx, eax
008dd0cc xor esi, esi
008dd0ce mov dword ptr [ebp - 0x24], ecx
008dd0d1 lea ecx, [ebp - 0x3c]
008dd0d4 mov dword ptr [ebp - 0x14], esi
008dd0d7 mov dword ptr [ebp - 0x40], esi
008dd0da call 0x7a7d50
008dd0df add eax, 2
008dd0e2 mov dword ptr [ebp - 0x44], eax
008dd0e5 mov eax, dword ptr [0xbfd65c]
008dd0ea mov edx, dword ptr [eax + 0x243624]
008dd0f0 mov ecx, dword ptr [eax]
008dd0f2 cmp edx, 2
008dd0f5 je 0x8dd340
008dd0fb cmp edx, 3
008dd0fe je 0x8dd340
008dd104 lea eax, [ecx - 1]
008dd107 cmp eax, 0xb
008dd10a ja 0x8dd326
008dd110 jmp dword ptr [eax*4 + 0x8dda4c]
008dd117 push 6
008dd119 lea ecx, [ebp - 0x3c]
008dd11c call 0x7a7d50
008dd121 cmp eax, 5
008dd124 ja 0x8dd4e7
008dd12a jmp dword ptr [eax*4 + 0x8dda7c]
008dd131 push 6
008dd133 lea ecx, [ebp - 0x3c]
008dd136 call 0x7a7d50
008dd13b cmp eax, 5
008dd13e ja 0x8dd4e7
008dd144 jmp dword ptr [eax*4 + 0x8dda94]
008dd14b push 5
008dd14d lea ecx, [ebp - 0x3c]
008dd150 call 0x7a7d50
008dd155 cmp eax, 4
008dd158 ja 0x8dd4e7
008dd15e jmp dword ptr [eax*4 + 0x8ddaac]
008dd165 push 2
008dd167 lea ecx, [ebp - 0x3c]
008dd16a call 0x7a7d50
008dd16f sub eax, 0
008dd172 je 0x8dd2ce
008dd178 sub eax, 1
008dd17b jne 0x8dd4e7
008dd181 mov esi, 0x101
008dd186 mov dword ptr [ebp - 0x40], 1
008dd18d mov dword ptr [ebp - 0x14], esi
008dd190 jmp 0x8dd4e7
008dd195 mov eax, dword ptr [0xbfd65c]
008dd19a lea ecx, [ebp - 0x3c]
008dd19d push 3
008dd19f cmp dword ptr [eax + 4], esi
008dd1a2 je 0x8dd44e
008dd1a8 call 0x7a7d50
008dd1ad sub eax, 0
008dd1b0 je 0x8dd493
008dd1b6 sub eax, 1
008dd1b9 je 0x8dd1d0
008dd1bb sub eax, 1
008dd1be jne 0x8dd4e7
008dd1c4 mov dword ptr [ebp - 0x14], 0x43
008dd1cb jmp 0x8dd4e7
008dd1d0 mov dword ptr [ebp - 0x14], 0x4f
008dd1d7 jmp 0x8dd4e7
008dd1dc mov eax, dword ptr [0xbfd65c]
008dd1e1 lea ecx, [ebp - 0x3c]
008dd1e4 push 2
008dd1e6 cmp dword ptr [eax + 4], esi
008dd1e9 je 0x8dd2fa
008dd1ef call 0x7a7d50
008dd1f4 sub eax, 0
008dd1f7 je 0x8dd493
008dd1fd sub eax, 1
008dd200 jne 0x8dd4e7
008dd206 mov dword ptr [ebp - 0x14], 0x33
008dd20d mov dword ptr [ebp - 0x40], 1
008dd214 jmp 0x8dd4e7
008dd219 mov eax, dword ptr [0xbfd65c]
008dd21e mov eax, dword ptr [eax + 0x18190]
008dd224 mov eax, dword ptr [eax + 0x1e84]
008dd22a dec eax
008dd22b cmp eax, 0x10
008dd22e ja 0x8dd2f5
008dd234 movzx eax, byte ptr [eax + 0x8ddae4]
008dd23b jmp dword ptr [eax*4 + 0x8ddac0]
008dd242 push 6
008dd244 lea ecx, [ebp - 0x3c]
008dd247 call 0x7a7d50
008dd24c cmp eax, 5
008dd24f ja 0x8dd4e7
008dd255 jmp dword ptr [eax*4 + 0x8ddaf8]
008dd25c push 6
008dd25e lea ecx, [ebp - 0x3c]
008dd261 call 0x7a7d50
008dd266 cmp eax, 5
008dd269 ja 0x8dd4e7
008dd26f jmp dword ptr [eax*4 + 0x8ddb10]
008dd276 mov dword ptr [ebp - 0x14], 0xea
008dd27d jmp 0x8dd4e7
008dd282 push 6
008dd284 lea ecx, [ebp - 0x3c]
008dd287 call 0x7a7d50
008dd28c cmp eax, 5
008dd28f ja 0x8dd4e7
008dd295 jmp dword ptr [eax*4 + 0x8ddb28]
008dd29c mov dword ptr [ebp - 0x14], 0xed
008dd2a3 jmp 0x8dd4e7
008dd2a8 push 5
008dd2aa lea ecx, [ebp - 0x3c]
008dd2ad call 0x7a7d50
008dd2b2 cmp eax, 4
008dd2b5 ja 0x8dd4e7
008dd2bb jmp dword ptr [eax*4 + 0x8ddb40]
008dd2c2 mov dword ptr [ebp - 0x14], 0xd8
008dd2c9 jmp 0x8dd4e7
008dd2ce mov dword ptr [ebp - 0x14], 0x17
008dd2d5 mov dword ptr [ebp - 0x40], 1
008dd2dc jmp 0x8dd4e7
008dd2e1 push 3
008dd2e3 lea ecx, [ebp - 0x3c]
008dd2e6 jmp 0x8dd1a8
008dd2eb push 2
008dd2ed lea ecx, [ebp - 0x3c]
008dd2f0 jmp 0x8dd1ef
008dd2f5 lea ecx, [ebp - 0x3c]
008dd2f8 push 2
008dd2fa call 0x7a7d50
008dd2ff sub eax, 0
008dd302 je 0x8dd319
008dd304 sub eax, 1
008dd307 jne 0x8dd4e7
008dd30d mov dword ptr [ebp - 0x14], 0xfc
008dd314 jmp 0x8dd4e7
008dd319 mov esi, 0x194
008dd31e mov dword ptr [ebp - 0x14], esi
008dd321 jmp 0x8dd4e7
008dd326 push 6
008dd328 lea ecx, [ebp - 0x3c]
008dd32b call 0x7a7d50
008dd330 cmp eax, 5
008dd333 ja 0x8dd4e7
008dd339 jmp dword ptr [eax*4 + 0x8ddb54]
008dd340 lea eax, [ecx - 1]
008dd343 cmp eax, 6
008dd346 ja 0x8dd4a5
008dd34c jmp dword ptr [eax*4 + 0x8ddb6c]
008dd353 push 6
008dd355 lea ecx, [ebp - 0x3c]
008dd358 call 0x7a7d50
008dd35d cmp eax, 5
008dd360 ja 0x8dd4e7
008dd366 jmp dword ptr [eax*4 + 0x8ddb88]
008dd36d mov dword ptr [ebp - 0x14], 0x17
008dd374 jmp 0x8dd4e7
008dd379 mov dword ptr [ebp - 0x14], 0x19
008dd380 jmp 0x8dd4e7
008dd385 mov dword ptr [ebp - 0x14], 0x16
008dd38c jmp 0x8dd4e7
008dd391 mov dword ptr [ebp - 0x14], 0xcd
008dd398 jmp 0x8dd4e7
008dd39d mov dword ptr [ebp - 0x14], 0x1a
008dd3a4 jmp 0x8dd4e7
008dd3a9 push 6
008dd3ab lea ecx, [ebp - 0x3c]
008dd3ae call 0x7a7d50
008dd3b3 cmp eax, 5
008dd3b6 ja 0x8dd4e7
008dd3bc jmp dword ptr [eax*4 + 0x8ddba0]
008dd3c3 mov dword ptr [ebp - 0x14], 0x26
008dd3ca jmp 0x8dd4e7
008dd3cf mov dword ptr [ebp - 0x14], 0x18
008dd3d6 jmp 0x8dd4e7
008dd3db mov dword ptr [ebp - 0x14], 0xe3
008dd3e2 jmp 0x8dd4e7
008dd3e7 mov dword ptr [ebp - 0x14], 0x29
008dd3ee jmp 0x8dd4e7
008dd3f3 mov dword ptr [ebp - 0x14], 0xd1
008dd3fa jmp 0x8dd4e7
008dd3ff push 5
008dd401 lea ecx, [ebp - 0x3c]
008dd404 call 0x7a7d50
008dd409 cmp eax, 4
008dd40c ja 0x8dd4e7
008dd412 jmp dword ptr [eax*4 + 0x8ddbb8]
008dd419 mov dword ptr [ebp - 0x14], 0x39
008dd420 jmp 0x8dd4e7
008dd425 mov dword ptr [ebp - 0x14], 0xdf
008dd42c jmp 0x8dd4e7
008dd431 mov dword ptr [ebp - 0x14], 0x38
008dd438 jmp 0x8dd4e7
008dd43d mov dword ptr [ebp - 0x14], 0xd5
008dd444 jmp 0x8dd4e7
008dd449 lea ecx, [ebp - 0x3c]
008dd44c push 3
008dd44e call 0x7a7d50
008dd453 sub eax, 0
008dd456 je 0x8dd319
008dd45c sub eax, 1
008dd45f je 0x8dd474
008dd461 sub eax, 1
008dd464 jne 0x8dd4e7
008dd46a mov esi, 0x195
008dd46f mov dword ptr [ebp - 0x14], esi
008dd472 jmp 0x8dd4e7
008dd474 mov dword ptr [ebp - 0x14], 0x32
008dd47b jmp 0x8dd4e7
008dd47d push 4
008dd47f lea ecx, [ebp - 0x3c]
008dd482 call 0x7a7d50
008dd487 cmp eax, 3
008dd48a ja 0x8dd4e7
008dd48c jmp dword ptr [eax*4 + 0x8ddbcc]
008dd493 mov dword ptr [ebp - 0x14], 0x14
008dd49a jmp 0x8dd4e7
008dd49c mov dword ptr [ebp - 0x14], 0x66
008dd4a3 jmp 0x8dd4e7
008dd4a5 push 6
008dd4a7 lea ecx, [ebp - 0x3c]
008dd4aa call 0x7a7d50
008dd4af cmp eax, 5
008dd4b2 ja 0x8dd4e7
008dd4b4 jmp dword ptr [eax*4 + 0x8ddbdc]
008dd4bb mov dword ptr [ebp - 0x14], 0x12
008dd4c2 jmp 0x8dd4e7
008dd4c4 mov dword ptr [ebp - 0x14], 0xde
008dd4cb jmp 0x8dd4e7
008dd4cd mov esi, 0x100
008dd4d2 mov dword ptr [ebp - 0x14], esi
008dd4d5 jmp 0x8dd4e7
008dd4d7 mov dword ptr [ebp - 0x14], 0xc
008dd4de jmp 0x8dd4e7
008dd4e0 mov dword ptr [ebp - 0x14], 0x55
008dd4e7 xor ecx, ecx
008dd4e9 mov dword ptr [ebp - 0x58], 0
008dd4f0 xor edi, edi
008dd4f2 mov dword ptr [ebp - 0x2c], ecx
008dd4f5 mov dword ptr [ebp - 0x54], edi
008dd4f8 mov dword ptr [ebp - 0x50], ecx
008dd4fb mov dword ptr [ebp - 4], 0x2c
008dd502 xor ebx, ebx
008dd504 mov eax, dword ptr [0xbfd65c]
008dd509 movss xmm2, dword ptr [0xb6aa3c]
008dd511 mov eax, dword ptr [eax + 0x18190]
008dd517 add eax, 0x724
008dd51c xor esi, esi
008dd51e mov dword ptr [ebp - 0x18], eax
008dd521 mov eax, dword ptr [eax + ebx*4]
008dd524 test eax, eax
008dd526 je 0x8dd634
008dd52c mov ecx, dword ptr [0xbfd65c]
008dd532 mov eax, dword ptr [eax + 0x24]
008dd535 cdq
008dd536 mov ecx, dword ptr [ecx + 0x18190]
008dd53c idiv dword ptr [ecx + 0xc]
008dd53f mov ecx, dword ptr [0xbfd65c]
008dd545 movd xmm0, edx
008dd549 cvtdq2ps xmm0, xmm0
008dd54c mulss xmm0, xmm2
008dd550 addss xmm0, xmm2
008dd554 movss dword ptr [ebp - 0x2c], xmm0
008dd559 movss dword ptr [ebp - 0x64], xmm0
008dd55e movd xmm0, eax
008dd562 lea eax, [ebp - 0x64]
008dd565 cvtdq2ps xmm0, xmm0
008dd568 push eax
008dd569 mulss xmm0, xmm2
008dd56d addss xmm0, dword ptr [0xb6ab20]
008dd575 movss dword ptr [ebp - 0x5c], xmm0
008dd57a movss dword ptr [ebp - 0x60], xmm0
008dd57f call 0x6d5e30
008dd584 movss xmm2, dword ptr [0xb6aa3c]
008dd58c movss xmm1, dword ptr [eax + 0x294]
008dd594 movss xmm0, dword ptr [eax + 0x298]
008dd59c subss xmm1, dword ptr [ebp - 0x2c]
008dd5a1 subss xmm0, dword ptr [ebp - 0x5c]
008dd5a6 mulss xmm1, xmm1
008dd5aa mulss xmm0, xmm0
008dd5ae addss xmm1, xmm0
008dd5b2 comiss xmm1, dword ptr [0xb6ad28]
008dd5b9 jbe 0x8dd634
008dd5bf mov eax, dword ptr [ebp - 0x18]
008dd5c2 mov ecx, dword ptr [0xbfd65c]
008dd5c8 mov eax, dword ptr [eax + ebx*4]
008dd5cb mov ecx, dword ptr [ecx + 0x18190]
008dd5d1 mov eax, dword ptr [eax + 0x24]
008dd5d4 cdq
008dd5d5 idiv dword ptr [ecx + 0xc]
008dd5d8 movd xmm0, edx
008dd5dc movd xmm1, eax
008dd5e0 cvtdq2ps xmm0, xmm0
008dd5e3 cvtdq2ps xmm1, xmm1
008dd5e6 mulss xmm0, xmm2
008dd5ea mulss xmm1, xmm2
008dd5ee addss xmm0, xmm2
008dd5f2 addss xmm1, dword ptr [0xb6ab20]
008dd5fa movss dword ptr [ebp - 0x4c], xmm0
008dd5ff movss dword ptr [ebp - 0x48], xmm1
008dd604 cmp edi, esi
008dd606 je 0x8dd619
008dd608 movss dword ptr [edi], xmm0
008dd60c movss dword ptr [edi + 4], xmm1
008dd611 add edi, 8
008dd614 mov dword ptr [ebp - 0x54], edi
008dd617 jmp 0x8dd634
008dd619 lea eax, [ebp - 0x4c]
008dd61c push eax
008dd61d push edi
008dd61e lea ecx, [ebp - 0x58]
008dd621 call 0x422130
008dd626 mov esi, dword ptr [ebp - 0x50]
008dd629 mov edi, dword ptr [ebp - 0x54]
008dd62c movss xmm2, dword ptr [0xb6aa3c]
008dd634 mov eax, dword ptr [ebp - 0x18]
008dd637 inc ebx
008dd638 cmp ebx, 8
008dd63b jb 0x8dd521
008dd641 mov dword ptr [ebp - 0x2c], esi
008dd644 mov esi, dword ptr [ebp - 0x14]
008dd647 cmp dword ptr [ebp - 0x58], edi
008dd64a jne 0x8dd68f
008dd64c mov ecx, dword ptr [0xbfd65c]
008dd652 lea eax, [ebp - 0x4c]
008dd655 push eax
008dd656 mov ecx, dword ptr [ecx + 0x18190]
008dd65c call 0x7ce9c0
008dd661 mov ebx, dword ptr [ebp - 0x2c]
008dd664 cmp edi, ebx
008dd666 je 0x8dd67a
008dd668 mov ecx, dword ptr [eax]
008dd66a mov eax, dword ptr [eax + 4]
008dd66d mov dword ptr [edi], ecx
008dd66f mov dword ptr [edi + 4], eax
008dd672 add edi, 8
008dd675 mov dword ptr [ebp - 0x54], edi
008dd678 jmp 0x8dd692
008dd67a push eax
008dd67b push edi
008dd67c lea ecx, [ebp - 0x58]
008dd67f call 0x422130
008dd684 mov ebx, dword ptr [ebp - 0x50]
008dd687 mov edi, dword ptr [ebp - 0x54]
008dd68a mov dword ptr [ebp - 0x2c], ebx
008dd68d jmp 0x8dd692
008dd68f mov ebx, dword ptr [ebp - 0x2c]
008dd692 lea ecx, [ebp - 0x3c]
008dd695 call 0x7a7e20
008dd69a mov eax, dword ptr [ebp - 0x3c]
008dd69d mov ecx, dword ptr [ebp - 0x44]
008dd6a0 and eax, 3
008dd6a3 add ecx, eax
008dd6a5 mov dword ptr [ebp - 0x18], eax
008dd6a8 mov dword ptr [ebp - 0x60], ecx
008dd6ab cmp eax, ecx
008dd6ad jge 0x8dd81a
008dd6b3 movss xmm2, dword ptr [0xb6a19c]
008dd6bb mov ebx, dword ptr [ebp - 0x3c]
008dd6be nop
008dd6c0 call 0x6c3d90
008dd6c5 movd xmm0, eax
008dd6c9 cvtdq2pd xmm0, xmm0
008dd6cd shr eax, 0x1f
008dd6d0 addsd xmm0, qword ptr [eax*8 + 0xb6c940]
008dd6d9 cvtpd2ps xmm1, xmm0
008dd6dd mulss xmm1, xmm2
008dd6e1 movss dword ptr [ebp - 0x14], xmm1
008dd6e6 test ebx, ebx
008dd6e8 jne 0x8dd702
008dd6ea push 0xb4d6c4
008dd6ef push 3
008dd6f1 call 0x95e330
008dd6f6 add esp, 8
008dd6f9 int3
008dd6fa movss xmm2, dword ptr [0xb6a19c]
008dd702 mov ecx, dword ptr [ebp - 0x38]
008dd705 mov eax, ebx
008dd707 shr eax, cl
008dd709 mov ecx, dword ptr [ebp - 0x34]
008dd70c xor eax, ebx
008dd70e mov edx, eax
008dd710 shl edx, cl
008dd712 mov ecx, dword ptr [ebp - 0x30]
008dd715 xor edx, eax
008dd717 mov ebx, edx
008dd719 shr ebx, cl
008dd71b xor ebx, edx
008dd71d call 0x6c3d90
008dd722 movd xmm0, eax
008dd726 cvtdq2pd xmm0, xmm0
008dd72a shr eax, 0x1f
008dd72d addsd xmm0, qword ptr [eax*8 + 0xb6c940]
008dd736 cvtpd2ps xmm0, xmm0
008dd73a mulss xmm0, xmm2
008dd73e mulss xmm0, dword ptr [0xb6a874]
008dd746 addss xmm0, xmm0
008dd74a movss dword ptr [ebp - 0x44], xmm0
008dd74f call 0x411fe0
008dd754 movss dword ptr [ebp - 0x5c], xmm0
008dd759 movss xmm0, dword ptr [ebp - 0x44]
008dd75e call 0x412010
008dd763 mov eax, dword ptr [ebp - 0x18]
008dd766 xor edx, edx
008dd768 push 0
008dd76a push 0
008dd76c push ecx
008dd76d mov ecx, edi
008dd76f movss xmm2, dword ptr [ebp - 0x14]
008dd774 sub ecx, dword ptr [ebp - 0x58]
008dd777 movaps xmm1, xmm2
008dd77a sar ecx, 3
008dd77d div ecx
008dd77f mov ecx, dword ptr [ebp - 0x58]
008dd782 mulss xmm1, dword ptr [ebp - 0x5c]
008dd787 mov dword ptr [esp], 0
008dd78e mulss xmm2, xmm0
008dd792 lea eax, [ecx + edx*8]
008dd795 mov ecx, dword ptr [0xbfd65c]
008dd79b mulss xmm1, dword ptr [0xb6a9c8]
008dd7a3 push eax
008dd7a4 mulss xmm2, dword ptr [0xb6a9c8]
008dd7ac lea eax, [ebp - 0x6c]
008dd7af mov ecx, dword ptr [ecx + 0x18190]
008dd7b5 push eax
008dd7b6 movss dword ptr [ebp - 0x44], xmm1
008dd7bb movss dword ptr [ebp - 0x14], xmm2
008dd7c0 call 0x7cf240
008dd7c5 movss xmm1, dword ptr [ebp - 0x14]
008dd7ca movss xmm0, dword ptr [ebp - 0x44]
008dd7cf mov ecx, dword ptr [0xbfd65c]
008dd7d5 addss xmm1, dword ptr [eax + 4]
008dd7da addss xmm0, dword ptr [eax]
008dd7de push ebx
008dd7df push 0
008dd7e1 push 0
008dd7e3 push 0xc02fec
008dd7e8 lea eax, [ebp - 0x4c]
008dd7eb movss dword ptr [ebp - 0x4c], xmm0
008dd7f0 push eax
008dd7f1 push dword ptr [ebp - 0x40]
008dd7f4 movss dword ptr [ebp - 0x48], xmm1
008dd7f9 push esi
008dd7fa call 0x422e20
008dd7ff mov eax, dword ptr [ebp - 0x18]
008dd802 movss xmm2, dword ptr [0xb6a19c]
008dd80a inc eax
008dd80b mov dword ptr [ebp - 0x18], eax
008dd80e cmp eax, dword ptr [ebp - 0x60]
008dd811 jl 0x8dd6c0
008dd817 mov ebx, dword ptr [ebp - 0x2c]
008dd81a mov edx, dword ptr [0xbfd65c]
008dd820 xor eax, eax
008dd822 mov esi, dword ptr [edx + 0x18190]
008dd828 mov ecx, dword ptr [esi + 0x12c4]
008dd82e add ecx, dword ptr [esi + 0x12c0]
008dd834 test ecx, ecx
008dd836 cmovg eax, ecx
008dd839 cmp eax, dword ptr [ebp - 0x24]
008dd83c jle 0x8dd90e
008dd842 xor eax, eax
008dd844 mov edi, 0x724
008dd849 nop dword ptr [eax]
008dd850 inc eax
008dd851 mov dword ptr [ebp - 0x2c], eax
008dd854 cmp eax, 8
008dd857 ja 0x8dd8c5
008dd859 mov eax, dword ptr [edx + 0x18190]
008dd85f mov esi, dword ptr [edi + eax]
008dd862 test esi, esi
008dd864 je 0x8dd8c2
008dd866 cmp dword ptr [esi + 0xc], 1
008dd86a je 0x8dd8c2
008dd86c mov ecx, esi
008dd86e mov dword ptr [esi + 0xc], 1
008dd875 call 0x6df520
008dd87a mov eax, dword ptr [esi + 0x158]
008dd880 cmp eax, 7
008dd883 je 0x8dd8aa
008dd885 cmp dword ptr [esi + 0x15c], 7
008dd88c je 0x8dd8aa
008dd88e cmp eax, 8
008dd891 je 0x8dd8aa
008dd893 cmp dword ptr [esi + 0x15c], 8
008dd89a je 0x8dd8aa
008dd89c cmp eax, 0x1d
008dd89f je 0x8dd8aa
008dd8a1 cmp dword ptr [esi + 0x15c], 0x1d
008dd8a8 jne 0x8dd8bc
008dd8aa push 4
008dd8ac push 0xb41d80
008dd8b1 lea ecx, [esi + 0x28c]
008dd8b7 call 0x407c80
008dd8bc mov edx, dword ptr [0xbfd65c]
008dd8c2 mov eax, dword ptr [ebp - 0x2c]
008dd8c5 add edi, 4
008dd8c8 cmp edi, 0x744
008dd8ce jl 0x8dd850
008dd8d0 mov eax, dword ptr [edx + 0x18190]
008dd8d6 mov eax, dword ptr [eax + 4]
008dd8d9 test byte ptr [eax + 0x44], 1
008dd8dd je 0x8dd8fb
008dd8df push -1
008dd8e1 push dword ptr [edx + 0x18194]
008dd8e7 mov ecx, edx
008dd8e9 call 0x70e0f0
008dd8ee mov edx, dword ptr [0xbfd65c]
008dd8f4 or dword ptr [eax + 0x44], 0x80
008dd8fb mov eax, dword ptr [edx + 0x18190]
008dd901 mov eax, dword ptr [eax + 4]
008dd904 and dword ptr [eax + 0x44], 0xfffffffe
008dd908 mov esi, dword ptr [edx + 0x18190]
008dd90e mov eax, dword ptr [esi + 4]
008dd911 test byte ptr [eax + 0x44], 1
008dd915 jne 0x8dd921
008dd917 mov eax, dword ptr [ebp - 0x1c]
008dd91a mov dword ptr [eax + 0xc], 4
008dd921 mov eax, dword ptr [ebp - 0x58]
008dd924 test eax, eax
008dd926 je 0x8dda2f
008dd92c sub ebx, eax
008dd92e sar ebx, 3
008dd931 push ebx
008dd932 push eax
008dd933 call 0x421f90
008dd938 jmp 0x8dda2f
008dd93d cmp eax, 0xa
008dd940 jb 0x8dd965
008dd942 cmp eax, 0xd
008dd945 ja 0x8dda2f
008dd94b mov ecx, dword ptr [0xbfd65c]
008dd951 add eax, -0xa
008dd954 push eax
008dd955 mov ecx, dword ptr [ecx + 0x18190]
008dd95b call 0x7de020
008dd960 jmp 0x8dda2f
008dd965 cmp eax, 9
008dd968 jne 0x8dda1f
008dd96e push 0
008dd970 push 0
008dd972 push 1
008dd974 lea eax, [ebp - 0x6c]
008dd977 push eax
008dd978 call 0x6dae90
008dd97d push eax
008dd97e call 0x6d5f90
008dd983 mov esi, eax
008dd985 test esi, esi
008dd987 jne 0x8dd997
008dd989 mov ecx, dword ptr [0xbfd65c]
008dd98f push eax
008dd990 call 0x412750
008dd995 mov esi, eax
008dd997 mov eax, dword ptr [0xbfd65c]
008dd99c mov eax, dword ptr [eax + 0x18190]
008dd9a2 mov ecx, dword ptr [eax + 0x12c4]
008dd9a8 add ecx, dword ptr [eax + 0x12c0]
008dd9ae xor eax, eax
008dd9b0 test ecx, ecx
008dd9b2 cmovg eax, ecx
008dd9b5 test eax, eax
008dd9b7 jle 0x8dda2f
008dd9b9 movss xmm2, dword ptr [0xb6a614]
008dd9c1 push ecx
008dd9c2 mov dword ptr [esp], 0x3f800000
008dd9c9 push 0
008dd9cb push 0x14
008dd9cd push 0x10b
008dd9d2 call 0x8b1480
008dd9d7 movss xmm2, dword ptr [0xb6a614]
008dd9df push ecx
008dd9e0 mov dword ptr [esp], 0x3f800000
008dd9e7 push 0
008dd9e9 push 0x14
008dd9eb push 0x21
008dd9ed call 0x8b1480
008dd9f2 mov ecx, dword ptr [0xbfd65c]
008dd9f8 push 0xf
008dd9fa call 0x6d5ad0
008dd9ff push 0
008dda01 push -1
008dda03 mov edx, 1
008dda08 mov ecx, 0x8dbfb0
008dda0d call 0x5ed350
008dda12 add esp, 8
008dda15 mov ecx, eax
008dda17 push esi
008dda18 call 0x6818e0
008dda1d jmp 0x8dda2f
008dda1f cmp eax, 3
008dda22 jne 0x8dda2f
008dda24 mov ecx, dword ptr [0xbfd65c]
008dda2a call 0x71b740
008dda2f mov ecx, dword ptr [ebp - 0xc]
008dda32 mov dword ptr fs:[0], ecx
008dda39 pop ecx
008dda3a pop edi
008dda3b pop esi
008dda3c pop ebx
008dda3d mov ecx, dword ptr [ebp - 0x10]
008dda40 xor ecx, ebp
008dda42 call 0x9eacd7
008dda47 mov esp, ebp
008dda49 pop ebp
008dda4a ret
