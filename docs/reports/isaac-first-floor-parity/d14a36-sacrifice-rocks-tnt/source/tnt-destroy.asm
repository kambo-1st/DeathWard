006ee780 push ebp
006ee781 mov ebp, esp
006ee783 and esp, 0xfffffff8
006ee786 sub esp, 0xc
006ee789 cmp byte ptr [ebp + 8], 0
006ee78d push edi
006ee78e mov edi, ecx
006ee790 je 0x6ee84f
006ee796 cmp dword ptr [edi + 0xc], 4
006ee79a jl 0x6ee7a5
006ee79c xor al, al
006ee79e pop edi
006ee79f mov esp, ebp
006ee7a1 pop ebp
006ee7a2 ret 4
006ee7a5 push 0
006ee7a7 push 0xb492ac
006ee7ac lea ecx, [edi + 0x40]
006ee7af mov dword ptr [edi + 0x3c], 0
006ee7b6 call 0x4054f0
006ee7bb mov eax, dword ptr [0xbfd65c]
006ee7c0 movss xmm1, dword ptr [0xb6aa3c]
006ee7c8 mov eax, dword ptr [eax + 0x18190]
006ee7ce mov ecx, dword ptr [eax + 0xc]
006ee7d1 mov eax, dword ptr [edi + 0x24]
006ee7d4 cdq
006ee7d5 idiv ecx
006ee7d7 mov eax, dword ptr [edi + 0x24]
006ee7da movd xmm0, edx
006ee7de cdq
006ee7df idiv ecx
006ee7e1 cvtdq2ps xmm0, xmm0
006ee7e4 lea ecx, [esp + 8]
006ee7e8 mulss xmm0, xmm1
006ee7ec addss xmm0, xmm1
006ee7f0 movss dword ptr [esp + 8], xmm0
006ee7f6 movd xmm0, eax
006ee7fa cvtdq2ps xmm0, xmm0
006ee7fd mulss xmm0, xmm1
006ee801 addss xmm0, dword ptr [0xb6ab20]
006ee809 movss dword ptr [esp + 0xc], xmm0
006ee80f call 0x6ee860
006ee814 mov ecx, dword ptr [edi + 0x24]
006ee817 cmp ecx, 0x1bf
006ee81d ja 0x6ee835
006ee81f mov eax, dword ptr [0xbfd65c]
006ee824 mov eax, dword ptr [eax + 0x18190]
006ee82a mov dword ptr [eax + ecx*4 + 0x76c], 0x384
006ee835 mov dword ptr [edi + 0xc], 4
006ee83c mov al, 1
006ee83e mov dword ptr [edi + 0x154], 0xffffffff
006ee848 pop edi
006ee849 mov esp, ebp
006ee84b pop ebp
006ee84c ret 4
006ee84f mov eax, dword ptr [edi]
006ee851 push 4
006ee853 mov eax, dword ptr [eax + 0x10]
006ee856 call eax
006ee858 pop edi
006ee859 mov esp, ebp
006ee85b pop ebp
006ee85c ret 4
