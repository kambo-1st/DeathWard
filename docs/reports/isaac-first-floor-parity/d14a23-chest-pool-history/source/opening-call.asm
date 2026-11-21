006bd63a xor al, al
006bd63c mov dword ptr [edx + 0x2b0], 0x40800000
006bd646 mov byte ptr [ebp - 0x42], al
006bd649 mov ecx, edi
006bd64b mov eax, dword ptr [edi + 0x2c]
006bd64e mov dword ptr [ebp - 0x54], eax
006bd651 mov al, byte ptr [edi + 0x47f]
006bd657 mov byte ptr [ebp - 0x41], al
006bd65a lea eax, [ebp - 0x78]
006bd65d push 1
006bd65f push eax
006bd660 call 0x6b1cc0
006bd665 mov dword ptr [ebp - 4], 0
006bd66c cmp dword ptr [edi + 0x2c], 0x35
006bd670 mov dword ptr [edi + 0x30], 0
006bd677 jne 0x6bd68e
006bd679 cmp dword ptr [ebp - 0x68], 0
006bd67d jne 0x6bd68e
006bd67f mov dword ptr [edi + 0x494], 0
006bd689 jmp 0x6be018
