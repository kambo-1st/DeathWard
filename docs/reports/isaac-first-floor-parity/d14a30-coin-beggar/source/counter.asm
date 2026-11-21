0063f0a5 inc dword ptr [edi + 0x36c]
0063f0ab mov eax, dword ptr [edi + 0x2c]
0063f0ae cmp eax, 0xd
0063f0b1 je 0x63f0fb
0063f0b3 cmp eax, 0x12
0063f0b6 je 0x63f0fb
0063f0b8 lea ecx, [edi + 0x334]
0063f0be push 4
0063f0c0 call 0x7a7d50
0063f0c5 push 4
0063f0c7 lea ecx, [edi + 0x334]
0063f0cd mov esi, eax
0063f0cf call 0x7a7d50
0063f0d4 push 2
0063f0d6 lea ecx, [edi + 0x334]
0063f0dc add esi, eax
0063f0de call 0x7a7d50
0063f0e3 lea ecx, [eax + esi]
0063f0e6 mov eax, dword ptr [0xbfd65c]
0063f0eb cmp dword ptr [eax + 0x243624], 1
0063f0f2 jne 0x63f134
0063f0f4 mov eax, 5
0063f0f9 jmp 0x63f12d
0063f0fb lea ecx, [edi + 0x334]
0063f101 push 3
0063f103 call 0x7a7d50
0063f108 push 2
0063f10a lea ecx, [edi + 0x334]
0063f110 mov esi, eax
0063f112 call 0x7a7d50
0063f117 lea ecx, [eax + esi]
0063f11a mov eax, dword ptr [0xbfd65c]
0063f11f cmp dword ptr [eax + 0x243624], 1
0063f126 jne 0x63f134
0063f128 mov eax, 2
0063f12d cmp ecx, eax
0063f12f cmovg eax, ecx
0063f132 mov ecx, eax
0063f134 cmp dword ptr [edi + 0x36c], ecx
0063f13a jle 0x63f171
0063f13c push 2
0063f13e lea ecx, [edi + 0x334]
0063f144 call 0x7a7d50
0063f149 push 0
0063f14b add eax, 2
0063f14e mov ecx, ebx
0063f150 push 0x2e
0063f152 mov dword ptr [edi + 0x36c], eax
0063f158 call 0x73af30
0063f15d test al, al
0063f15f je 0x63f167
0063f161 inc dword ptr [edi + 0x36c]
0063f167 push 1
0063f169 lea ecx, [edi + 0x3c]
0063f16c jmp 0x63ece7
0063f171 push 1
0063f173 push 0xb46910
0063f178 lea ecx, [edi + 0x3c]
0063f17b jmp 0x63ecf6
