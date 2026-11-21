006ee920 push ebp
006ee921 mov ebp, esp
006ee923 sub esp, 0x1c
006ee926 movq xmm0, qword ptr [0xa08aac]
006ee92e push ebx
006ee92f mov ebx, dword ptr [0xa08ab4]
006ee935 push esi
006ee936 mov esi, dword ptr [ebp + 8]
006ee939 movq qword ptr [ebp - 0x14], xmm0
006ee93e push edi
006ee93f mov edi, ecx
006ee941 test esi, esi
006ee943 jne 0x6ee955
006ee945 push 0xb4d6c4
006ee94a push 3
006ee94c call 0x95e330
006ee951 add esp, 8
006ee954 int3
006ee955 mov ecx, dword ptr [ebp - 0x14]
006ee958 mov edx, esi
006ee95a shr edx, cl
006ee95c mov ecx, dword ptr [ebp - 0x10]
006ee95f xor edx, esi
006ee961 mov eax, edx
006ee963 shl eax, cl
006ee965 mov ecx, ebx
006ee967 xor eax, edx
006ee969 mov esi, eax
006ee96b shr esi, cl
006ee96d xor esi, eax
006ee96f mov eax, 0x51eb851f
006ee974 mul esi
006ee976 mov ecx, esi
006ee978 shr edx, 5
006ee97b imul eax, edx, 0x64
006ee97e sub ecx, eax
006ee980 jne 0x6eea3f
006ee986 push ecx
006ee987 push 1
006ee989 mov edx, edi
006ee98b lea ecx, [ebp - 8]
006ee98e call 0x6c3450
006ee993 add esp, 8
006ee996 test esi, esi
006ee998 jne 0x6ee9aa
006ee99a push 0xb4d6c4
006ee99f push 3
006ee9a1 call 0x95e330
006ee9a6 add esp, 8
006ee9a9 int3
006ee9aa mov ecx, dword ptr [ebp - 0x14]
006ee9ad mov eax, esi
006ee9af shr eax, cl
006ee9b1 mov ecx, dword ptr [ebp - 0x10]
006ee9b4 xor eax, esi
006ee9b6 mov esi, dword ptr [0xbfd65c]
006ee9bc mov edx, eax
006ee9be shl edx, cl
006ee9c0 mov ecx, ebx
006ee9c2 xor edx, eax
006ee9c4 mov eax, edx
006ee9c6 shr eax, cl
006ee9c8 xor eax, edx
006ee9ca test al, 1
006ee9cc jne 0x6ee9fd
006ee9ce mov eax, dword ptr [esi + 0x1ad58]
006ee9d4 cmp byte ptr [eax + 0x194], 0
006ee9db je 0x6ee9fd
006ee9dd cmp byte ptr [eax + 0x195], 0
006ee9e4 je 0x6ee9fd
006ee9e6 mov byte ptr [eax + 0x194], 0
006ee9ed dec dword ptr [esi + 0x1ad64]
006ee9f3 call 0x6c3d90
006ee9f8 push eax
006ee9f9 push 0x32
006ee9fb jmp 0x6eea2a
006ee9fd mov eax, dword ptr [esi + 0x1ad58]
006eea03 cmp byte ptr [eax + 0x14c], 0
006eea0a je 0x6eea3f
006eea0c cmp byte ptr [eax + 0x14d], 0
006eea13 je 0x6eea3f
006eea15 mov byte ptr [eax + 0x14c], 0
006eea1c dec dword ptr [esi + 0x1ad64]
006eea22 call 0x6c3d90
006eea27 push eax
006eea28 push 0x29
006eea2a push 0
006eea2c lea eax, [ebp - 8]
006eea2f mov ecx, esi
006eea31 push eax
006eea32 push edi
006eea33 push 0x15e
006eea38 push 5
006eea3a call 0x422e20
006eea3f pop edi
006eea40 pop esi
006eea41 pop ebx
006eea42 mov esp, ebp
006eea44 pop ebp
006eea45 ret
