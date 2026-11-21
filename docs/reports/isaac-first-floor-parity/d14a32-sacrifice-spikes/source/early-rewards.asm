006db659 cmp ecx, 0xa
006db65c ja 0x6dbc5b
006db662 jmp dword ptr [ecx*4 + 0x6dbcd4]
006db669 mov ecx, dword ptr [0xbfd65c]
006db66f test byte ptr [ecx + 0x1822e], 1
006db676 je 0x6db6f4
006db678 push 0
006db67a call 0x412750
006db67f cmp dword ptr [eax + 0x12b4], 0
006db686 jg 0x6db6f4
006db688 lea ecx, [ebp - 0x20]
006db68b call 0x7a7e20
006db690 lea ecx, [ebp - 0x20]
006db693 mov dword ptr [ebp + 0x10], 0x43a00000
006db69a mov dword ptr [ebp + 0x14], 0x43aa0000
006db6a1 call 0x7a7e20
006db6a6 push eax
006db6a7 push 1
006db6a9 push 0
006db6ab push 0xc02fec
006db6b0 push 0
006db6b2 push 0
006db6b4 push ecx
006db6b5 mov ecx, dword ptr [0xbfd65c]
006db6bb lea eax, [ebp + 0x10]
006db6be mov dword ptr [esp], 0
006db6c5 push eax
006db6c6 lea eax, [ebp - 0x10]
006db6c9 mov ecx, dword ptr [ecx + 0x18190]
006db6cf push eax
006db6d0 call 0x7cf240
006db6d5 mov ecx, dword ptr [0xbfd65c]
006db6db push eax
006db6dc push 0x28
006db6de push 5
006db6e0 call 0x422e20
006db6e5 mov eax, dword ptr [ebx + 0x2c]
006db6e8 mov dword ptr [ebx + 0x20], eax
006db6eb pop edi
006db6ec pop esi
006db6ed pop ebx
006db6ee mov esp, ebp
006db6f0 pop ebp
006db6f1 ret 0x14
006db6f4 push 2
006db6f6 lea ecx, [ebp - 0x20]
006db6f9 call 0x7a7d50
006db6fe test eax, eax
006db700 jne 0x6dbcc5
006db706 lea ecx, [ebp - 0x20]
006db709 mov dword ptr [ebp + 0x10], 0x43a00000
006db710 mov dword ptr [ebp + 0x14], 0x43aa0000
006db717 call 0x7a7e20
006db71c push eax
006db71d push 1
006db71f push 0
006db721 push 0xc02fec
006db726 push 0
006db728 push 0
006db72a push ecx
006db72b mov ecx, dword ptr [0xbfd65c]
006db731 lea eax, [ebp + 0x10]
006db734 mov dword ptr [esp], 0
006db73b push eax
006db73c lea eax, [ebp - 0x10]
006db73f mov ecx, dword ptr [ecx + 0x18190]
006db745 push eax
006db746 call 0x7cf240
006db74b mov ecx, dword ptr [0xbfd65c]
006db751 push eax
006db752 push 0x14
006db754 push 5
006db756 call 0x422e20
006db75b mov eax, dword ptr [ebx + 0x2c]
006db75e mov dword ptr [ebx + 0x20], eax
006db761 pop edi
006db762 pop esi
006db763 pop ebx
006db764 mov esp, ebp
006db766 pop ebp
006db767 ret 0x14
