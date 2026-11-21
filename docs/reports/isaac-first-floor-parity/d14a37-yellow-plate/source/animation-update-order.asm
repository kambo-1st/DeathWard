008db3a0 push ebp
008db3a1 mov ebp, esp
008db3a3 and esp, 0xfffffff8
008db3a6 push ecx
008db3a7 push esi
008db3a8 mov esi, ecx
008db3aa cmp byte ptr [esi + 0x149], 0
008db3b1 je 0x8db3c6
008db3b3 lea ecx, [esi + 0x70]
008db3b6 call 0x403d60
008db3bb lea ecx, [esi + 0x90]
008db3c1 call 0x403d60
008db3c6 mov eax, dword ptr [esi + 8]
008db3c9 mov ecx, esi
008db3cb sub eax, 2
008db3ce je 0x8db3d7
008db3d0 call 0x8db430
008db3d5 jmp 0x8db3dc
008db3d7 call 0x8dba40
008db3dc mov ecx, dword ptr [esi + 0x24]
008db3df mov edx, dword ptr [0xbfd65c]
008db3e5 cmp ecx, 0x1bf
008db3eb ja 0x8db400
008db3ed mov eax, dword ptr [edx + 0x18190]
008db3f3 cmp dword ptr [eax + ecx*4 + 0x76c], 0x12c
008db3fe jge 0x8db41f
008db400 cmp dword ptr [esi + 0xc], 0
008db404 jne 0x8db41f
008db406 cmp ecx, 0x1bf
008db40c ja 0x8db41f
008db40e mov eax, dword ptr [edx + 0x18190]
008db414 mov dword ptr [eax + ecx*4 + 0x76c], 0x12c
008db41f pop esi
008db420 mov esp, ebp
008db422 pop ebp
