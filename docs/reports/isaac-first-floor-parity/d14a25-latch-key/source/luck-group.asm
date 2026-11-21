00739c75 push 0
00739c77 push 0x157
00739c7c mov ecx, edi
00739c7e movd xmm0, eax
00739c82 cvtdq2ps xmm0, xmm0
00739c85 addss xmm0, dword ptr [ebp - 0x42c]
00739c8d movss dword ptr [ebp - 0x42c], xmm0
00739c95 call 0x73b3b0
00739c9a push 0
00739c9c push 0x163
00739ca1 mov ecx, edi
00739ca3 movd xmm0, eax
00739ca7 cvtdq2ps xmm0, xmm0
00739caa addss xmm0, dword ptr [ebp - 0x42c]
00739cb2 movss dword ptr [ebp - 0x42c], xmm0
