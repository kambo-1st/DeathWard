0063e7cd mov edx, dword ptr [esi + 0x28]
0063e7d0 cmp edx, 1
0063e7d3 jne 0x63f5c5
0063e7d9 mov eax, dword ptr [edi + 0x2c]
0063e7dc cmp eax, 0xc
0063e7df je 0x63f5c5
0063e7e5 mov ecx, dword ptr [edi + 0x360]
0063e7eb cmp ecx, edx
0063e7ed jne 0x63e831
0063e7ef cmp word ptr [edi + 0x36a], 0
0063e7f7 jg 0x63f5c5
0063e7fd cmp eax, 4
0063e800 je 0x63e81b
0063e802 cmp eax, 5
0063e805 je 0x63e81b
0063e807 cmp eax, 7
0063e80a je 0x63e81b
0063e80c cmp eax, 9
0063e80f je 0x63e81b
0063e811 cmp eax, 0xd
0063e814 je 0x63e81b
0063e816 cmp eax, 0x12
0063e819 jne 0x63e848
0063e81b mov eax, dword ptr [edi + 0x70]
0063e81e test eax, eax
0063e820 je 0x63e848
0063e822 cmp byte ptr [eax + 0x34], 0
0063e826 jne 0x63e848
0063e828 cmp byte ptr [edi + 0x80], 0
0063e82f jmp 0x63e842
0063e831 cmp ecx, 2
0063e834 jne 0x63f5c5
0063e83a cmp eax, 6
0063e83d je 0x63e848
0063e83f cmp eax, 0xf
0063e842 jne 0x63f5c5
0063e848 mov eax, esi
0063e84a cmp dword ptr [eax + 0x130c], 0x28
0063e851 jne 0x63e861
0063e853 mov ebx, dword ptr [eax + 0x1d80]
0063e859 mov dword ptr [esp + 0x14], ebx
0063e85d test ebx, ebx
0063e85f jne 0x63e867
0063e861 mov ebx, eax
0063e863 mov dword ptr [esp + 0x14], eax
0063e867 mov eax, dword ptr [ebx + 0x16a8]
0063e86d mov ecx, dword ptr [ebx + 0x16a4]
0063e873 sub eax, ecx
0063e875 and eax, 0xfffffff0
0063e878 cmp eax, 0x160
0063e87d jg 0x63e894
0063e87f push 0xb467f4
0063e884 push 3
0063e886 call 0x95e330
0063e88b mov ecx, dword ptr [ebx + 0x16a4]
0063e891 add esp, 8
0063e894 cmp byte ptr [esp + 0xf], 0
0063e899 lea eax, [ecx + 0x160]
0063e89f mov dword ptr [esp + 0x1c], eax
0063e8a3 jne 0x63ea6a
0063e8a9 mov ecx, dword ptr [edi + 0x2c]
0063e8ac lea eax, [ecx - 1]
0063e8af cmp eax, 0x11
0063e8b2 ja 0x63ee90
0063e8b8 movzx eax, byte ptr [eax + 0x63f648]
0063e8bf jmp dword ptr [eax*4 + 0x63f628]
0063e8c6 mov eax, dword ptr [edi + 0x360]
0063e8cc cmp eax, 2
0063e8cf je 0x63ea6a
0063e8d5 cmp eax, 1
0063e8d8 jne 0x63ee90
0063e8de cmp dword ptr [ebx + 0x12b8], 0
0063e8e5 jle 0x63ee90
0063e8eb push -1
0063e8ed jmp 0x63ea63
