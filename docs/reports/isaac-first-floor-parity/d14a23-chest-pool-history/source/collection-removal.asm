00701bd0 push ebp
00701bd1 mov ebp, esp
00701bd3 and esp, 0xfffffff8
00701bd6 push ecx
00701bd7 push ebx
00701bd8 push esi
00701bd9 mov esi, dword ptr [ebp + 8]
00701bdc push edi
00701bdd mov edi, ecx
00701bdf test esi, esi
00701be1 jns 0x701bee
00701be3 mov al, 1
00701be5 pop edi
00701be6 pop esi
00701be7 pop ebx
00701be8 mov esp, ebp
00701bea pop ebp
00701beb ret 0xc
00701bee cmp byte ptr [ebp + 0xc], 0
00701bf2 je 0x701c17
00701bf4 mov ecx, dword ptr [0xbfd680]
00701bfa push esi
00701bfb lea ecx, [ecx + 0x29e84]
00701c01 call 0x6fe5e0
00701c06 test eax, eax
00701c08 je 0x701c25
00701c0a push -1
00701c0c mov ecx, eax
00701c0e call 0x6fe950
00701c13 test al, al
00701c15 je 0x701c25
00701c17 mov eax, dword ptr [0xbfd65c]
00701c1c cmp dword ptr [eax + 0x1c319c], 0x2b
00701c23 jne 0x701c30
00701c25 xor al, al
00701c27 pop edi
00701c28 pop esi
00701c29 pop ebx
00701c2a mov esp, ebp
00701c2c pop ebp
00701c2d ret 0xc
00701c30 mov bl, byte ptr [ebp + 0x10]
00701c33 cmp esi, 0x1e4
00701c39 jne 0x701c7f
00701c3b test bl, bl
00701c3d jne 0x701c7f
00701c3f push 0
00701c41 push 0
00701c43 push 0x126
00701c48 mov ecx, edi
00701c4a call 0x701bd0
00701c4f mov eax, dword ptr [edi + 0x67c]
00701c55 mov ecx, esi
00701c57 shr ecx, 5
00701c5a and esi, 0x1f
00701c5d mov edx, dword ptr [eax + ecx*4]
00701c60 lea edi, [eax + ecx*4]
00701c63 mov eax, 1
00701c68 mov ecx, esi
00701c6a shl eax, cl
00701c6c test edx, eax
00701c6e sete al
00701c71 bts edx, esi
00701c74 mov dword ptr [edi], edx
00701c76 pop edi
00701c77 pop esi
00701c78 pop ebx
00701c79 mov esp, ebp
00701c7b pop ebp
00701c7c ret 0xc
00701c7f mov eax, dword ptr [edi + 0x67c]
00701c85 mov ecx, esi
00701c87 shr ecx, 5
00701c8a and esi, 0x1f
00701c8d mov edx, dword ptr [eax + ecx*4]
00701c90 lea edi, [eax + ecx*4]
00701c93 mov eax, 1
00701c98 mov ecx, esi
00701c9a shl eax, cl
00701c9c test edx, eax
00701c9e sete al
00701ca1 test bl, bl
00701ca3 jne 0x701caa
00701ca5 bts edx, esi
00701ca8 mov dword ptr [edi], edx
00701caa pop edi
00701cab pop esi
00701cac pop ebx
00701cad mov esp, ebp
00701caf pop ebp
