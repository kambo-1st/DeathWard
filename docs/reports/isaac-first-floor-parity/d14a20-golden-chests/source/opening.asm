006c1e60 push 0
006c1e62 push 0x13
006c1e64 mov ecx, edi
006c1e66 call 0x73b950
006c1e6b test al, al
006c1e6d jne 0x6c1ec5
006c1e6f mov eax, dword ptr [esi + 0x2c]
006c1e72 cmp eax, 0x3c
006c1e75 je 0x6c1e81
006c1e77 cmp eax, 0x35
006c1e7a je 0x6c1e81
006c1e7c cmp eax, 0x37
006c1e7f jne 0x6c1ec5
006c1e81 cmp dword ptr [esi + 0x30], 0
006c1e85 je 0x6c1f4c
006c1e8b cmp byte ptr [esi + 0x47f], 0
006c1e92 je 0x6c1eb4
006c1e94 mov eax, dword ptr [edi + 0x12b8]
006c1e9a test eax, eax
006c1e9c setg cl
006c1e9f mov byte ptr [ebp - 0x70], cl
006c1ea2 test eax, eax
006c1ea4 jle 0x6c1ebd
006c1ea6 push -1
006c1ea8 mov ecx, edi
006c1eaa call 0x725740
006c1eaf mov cl, byte ptr [ebp - 0x70]
006c1eb2 jmp 0x6c1ebd
006c1eb4 mov ecx, edi
006c1eb6 call 0x726070
006c1ebb mov cl, al
006c1ebd test cl, cl
006c1ebf je 0x6c1f4c
006c1ec5 mov eax, dword ptr [esi + 0x2c]
006c1ec8 mov ecx, esi
006c1eca push edi
006c1ecb mov dword ptr [ebp - 0x14], eax
006c1ece call 0x6bd410
006c1ed3 test al, al
006c1ed5 je 0x6c1f48
