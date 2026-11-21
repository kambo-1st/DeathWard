006dfe30 push ecx
006dfe31 push esi
006dfe32 mov esi, ecx
006dfe34 mov ecx, dword ptr [0xbfd65c]
006dfe3a push edi
006dfe3b mov eax, dword ptr [ecx + 0x243624]
006dfe41 cmp eax, 2
006dfe44 je 0x6dfe6a
006dfe46 cmp eax, 3
006dfe49 je 0x6dfe6a
006dfe4b mov eax, dword ptr [ecx]
006dfe4d cmp eax, 0xb
006dfe50 je 0x6dfe57
006dfe52 cmp eax, 0xc
006dfe55 jne 0x6dfe6a
006dfe57 mov eax, dword ptr [ecx + 0x18190]
006dfe5d mov eax, dword ptr [eax + 4]
006dfe60 test byte ptr [eax + 0x44], 1
006dfe64 je 0x6dff5c
006dfe6a cmp dword ptr [esi + 0x15c], 0
006dfe71 je 0x6dff5c
006dfe77 cmp dword ptr [esi + 0xc], 2
006dfe7b je 0x6dff5c
006dfe81 cmp dword ptr [ecx], 0xd
006dfe84 je 0x6dff5c
006dfe8a push 1
006dfe8c push 0
006dfe8e add ecx, 0x1ba40
006dfe94 push 0x88
006dfe99 call 0x91d550
006dfe9e test eax, eax
006dfea0 je 0x6dfeb7
006dfea2 mov eax, dword ptr [esi + 8]
006dfea5 cmp eax, 1
006dfea8 je 0x6dff56
006dfeae cmp eax, 2
006dfeb1 je 0x6dff56
006dfeb7 mov edi, dword ptr [esi + 0x158]
006dfebd cmp edi, 1
006dfec0 jne 0x6dfee6
006dfec2 cmp dword ptr [esi + 0x15c], edi
006dfec8 jne 0x6dfeeb
006dfeca mov eax, dword ptr [esi + 8]
006dfecd cmp eax, edi
006dfecf je 0x6dfef4
006dfed1 cmp eax, 4
006dfed4 je 0x6dfef4
006dfed6 cmp eax, 2
006dfed9 je 0x6dfef4
006dfedb cmp eax, 5
006dfede je 0x6dfef4
006dfee0 mov al, 1
006dfee2 pop edi
006dfee3 pop esi
006dfee4 pop ecx
006dfee5 ret
006dfee6 cmp edi, 7
006dfee9 je 0x6dff0e
006dfeeb cmp dword ptr [esi + 0x15c], 7
006dfef2 je 0x6dff0e
006dfef4 push 8
006dfef6 mov ecx, esi
006dfef8 call 0x5b7550
006dfefd test al, al
006dfeff jne 0x6dff0e
006dff01 push 0x1d
006dff03 mov ecx, esi
006dff05 call 0x5b7550
006dff0a test al, al
006dff0c je 0x6dff50
006dff0e cmp edi, 5
006dff11 je 0x6dff50
006dff13 cmp dword ptr [esi + 0x15c], 5
006dff1a je 0x6dff50
006dff1c mov eax, dword ptr [0xbfd65c]
006dff21 mov ecx, dword ptr [eax + 0x18190]
006dff27 cmp byte ptr [ecx + 0x711c], 0
006dff2e jne 0x6dff35
006dff30 cmp edi, 6
006dff33 jne 0x6dff3e
006dff35 mov eax, dword ptr [ecx + 4]
006dff38 test byte ptr [eax + 0x44], 1
006dff3c je 0x6dff50
006dff3e cmp edi, 0xb
006dff41 jne 0x6dff56
006dff43 mov eax, dword ptr [ecx + 4]
006dff46 mov eax, dword ptr [eax + 0x44]
006dff49 shr eax, 3
006dff4c test al, 1
006dff4e jne 0x6dff56
006dff50 cmp dword ptr [esi + 8], 3
006dff54 jne 0x6dff5c
006dff56 mov al, 1
006dff58 pop edi
006dff59 pop esi
006dff5a pop ecx
006dff5b ret
006dff5c pop edi
006dff5d xor al, al
006dff5f pop esi
006dff60 pop ecx
006dff61 ret
