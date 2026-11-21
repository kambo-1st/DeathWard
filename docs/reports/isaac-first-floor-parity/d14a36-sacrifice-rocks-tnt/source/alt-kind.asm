006e8bc0 test ecx, ecx
006e8bc2 jne 0x6e8bd5
006e8bc4 mov eax, dword ptr [0xbfd65c]
006e8bc9 mov eax, dword ptr [eax + 0x18190]
006e8bcf mov ecx, dword ptr [eax + 0x1e84]
006e8bd5 add ecx, -4
006e8bd8 cmp ecx, 0x37
006e8bdb ja 0x6e8c03
006e8bdd movzx eax, byte ptr [ecx + 0x6e8c20]
006e8be4 jmp dword ptr [eax*4 + 0x6e8c0c]
006e8beb mov eax, 2
006e8bf0 ret
006e8bf1 mov eax, 3
006e8bf6 ret
006e8bf7 mov eax, 4
006e8bfc ret
006e8bfd mov eax, 5
006e8c02 ret
006e8c03 mov eax, 1
006e8c08 ret
