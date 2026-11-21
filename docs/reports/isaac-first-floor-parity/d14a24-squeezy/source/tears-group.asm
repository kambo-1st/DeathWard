0072fbcd push 0
0072fbcf push 0xff
0072fbd4 mov ecx, edi
0072fbd6 add esi, eax
0072fbd8 call 0x73b3b0
0072fbdd push 0
0072fbdf push 0x73
0072fbe1 mov ecx, edi
0072fbe3 add esi, eax
0072fbe5 call 0x73b3b0
0072fbea add esi, eax
0072fbec push 0
0072fbee push 0x48
0072fbf0 mov ecx, edi
0072fbf2 call 0x73b3b0
0072fbf7 add eax, esi
0072fbf9 mov ecx, edi
0072fbfb push 0
0072fbfd push 0xc4
0072fc02 movd xmm0, eax
0072fc06 cvtdq2ps xmm0, xmm0
0072fc09 mulss xmm0, dword ptr [0xb6a480]
0072fc11 addss xmm0, dword ptr [ebp - 0x42c]
0072fc19 movss dword ptr [ebp - 0x42c], xmm0
0072fc21 call 0x73b3b0
0072fc26 push 0
0072fc28 push 0xb6
0072fc2d mov ecx, edi
0072fc2f mov esi, eax
0072fc31 call 0x73b3b0
0072fc36 push 0x60
0072fc38 mov ecx, edi
0072fc3a sub esi, eax
0072fc3c call 0x78d4c0
0072fc41 push 0x1a
0072fc43 mov ecx, edi
0072fc45 add esi, eax
0072fc47 call 0x78d4c0
0072fc4c push 0xb
0072fc4e mov ecx, edi
0072fc50 add esi, eax
0072fc52 call 0x78d4c0
0072fc57 push 0xa
0072fc59 mov ecx, edi
0072fc5b add esi, eax
0072fc5d call 0x78d4c0
0072fc62 add eax, esi
0072fc64 mov ecx, edi
0072fc66 push 0
0072fc68 push 0xbd
0072fc6d movd xmm0, eax
0072fc71 cvtdq2ps xmm0, xmm0
0072fc74 mulss xmm0, dword ptr [0xb6a434]
0072fc7c addss xmm0, dword ptr [ebp - 0x42c]
0072fc84 movss dword ptr [ebp - 0x42c], xmm0
