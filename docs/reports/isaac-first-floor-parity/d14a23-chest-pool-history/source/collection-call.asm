006c1238 mov eax, dword ptr [0xbfd65c]
006c123d push 0
006c123f push 0
006c1241 push dword ptr [ebp - 0x2c]
006c1244 lea ecx, [eax + 0x1a5cc]
006c124a call 0x701bd0
006c124f mov eax, dword ptr [esi + 0x2c]
006c1252 mov byte ptr [ebp - 0x6f], 0
006c1256 mov dword ptr [ebp - 0x9c], eax
006c125c cmp eax, 0x64
006c125f je 0x6c1280
006c1261 mov eax, dword ptr [esi + 0x294]
006c1267 mov dword ptr [esi + 0x28c], eax
006c126d mov eax, dword ptr [esi + 0x298]
006c1273 mov dword ptr [esi + 0x290], eax
006c1279 mov dword ptr [esi + 0x2c], 0x64
