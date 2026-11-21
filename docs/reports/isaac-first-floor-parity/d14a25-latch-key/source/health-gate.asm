0072b689 cmp byte ptr [ebp + 0x10], 0
0072b68d mov eax, 0xc
0072b692 je 0x72b74f
0072b698 cmp dword ptr [esi + 0x2c], 0
0072b69c jne 0x72b74f
0072b6a2 cmp byte ptr [esi + 0x1f88], 0
0072b6a9 jne 0x72b74f
0072b6af cmp dword ptr [esi + 0x130c], 0x24
0072b6b6 mov ecx, dword ptr [ebp - 0x48]
0072b6b9 mov edi, dword ptr [ecx + 0x5c]
0072b6bc jne 0x72b6c5
0072b6be cmp edi, eax
0072b6c0 cmovl eax, edi
0072b6c3 mov edi, eax
0072b6c5 push dword ptr [ecx + 0x68]
0072b6c8 mov eax, dword ptr [esi + 0x1290]
0072b6ce mov ecx, esi
0072b6d0 mov dword ptr [ebp - 0x54], eax
0072b6d3 call 0x725810
0072b6d8 mov eax, dword ptr [ebp - 0x48]
0072b6db mov ecx, esi
0072b6dd push dword ptr [eax + 0x6c]
0072b6e0 call 0x7258c0
0072b6e5 mov eax, dword ptr [ebp - 0x48]
0072b6e8 mov ecx, esi
0072b6ea push dword ptr [eax + 0x70]
0072b6ed call 0x725740
0072b6f2 mov eax, dword ptr [ebp - 0x48]
0072b6f5 mov ecx, esi
0072b6f7 push 0
0072b6f9 push dword ptr [eax + 0x58]
0072b6fc call 0x724d50
0072b701 push 0
0072b703 push edi
0072b704 mov ecx, esi
0072b706 call 0x724f00
0072b70b mov edi, dword ptr [ebp - 0x48]
0072b70e mov ecx, esi
0072b710 push dword ptr [edi + 0x60]
0072b713 call 0x725130
0072b718 push dword ptr [edi + 0x64]
0072b71b mov ecx, esi
0072b71d call 0x725380
0072b722 mov ecx, esi
0072b724 call 0x78cdc0
0072b729 cmp eax, 3
0072b72c je 0x72b737
0072b72e call 0x78cdc0
0072b733 test eax, eax
0072b735 jne 0x72b752
0072b737 mov eax, dword ptr [edi + 0x58]
0072b73a sub eax, dword ptr [esi + 0x1290]
0072b740 add eax, dword ptr [ebp - 0x54]
0072b743 test eax, eax
0072b745 jle 0x72b752
0072b747 add dword ptr [esi + 0x1870], eax
0072b74d jmp 0x72b752
0072b74f mov edi, dword ptr [ebp - 0x48]
