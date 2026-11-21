008db6d8 cmp dword ptr [edi + 0x74], 0
008db6dc je 0x8db6eb
008db6de cmp byte ptr [edi + 0x84], 0
008db6e5 jne 0x8db771
008db6eb cmp dword ptr [edi + 0xc], 0
008db6ef jne 0x8db771
008db6f5 mov dword ptr [edi + 0xc], 3
008db6fc mov esi, dword ptr [edi + 0x74]
008db6ff test esi, esi
008db701 je 0x8db748
008db703 cmp dword ptr [esi + 0x14], 0x10
008db707 mov eax, esi
008db709 jb 0x8db70d
008db70b mov eax, dword ptr [esi]
008db70d mov ecx, 0xb59578
008db712 mov dl, byte ptr [eax]
008db714 cmp dl, byte ptr [ecx]
008db716 jne 0x8db732
008db718 test dl, dl
008db71a je 0x8db72e
008db71c mov dl, byte ptr [eax + 1]
008db71f cmp dl, byte ptr [ecx + 1]
008db722 jne 0x8db732
008db724 add eax, 2
008db727 add ecx, 2
008db72a test dl, dl
008db72c jne 0x8db712
008db72e xor eax, eax
008db730 jmp 0x8db737
008db732 sbb eax, eax
008db734 or eax, 1
008db737 test eax, eax
008db739 jne 0x8db748
008db73b cmp byte ptr [esi + 0x34], al
008db73e je 0x8db76a
008db740 cmp byte ptr [edi + 0x84], al
008db746 jne 0x8db76a
008db748 push 1
008db74a push 0xb59578
008db74f lea ecx, [edi + 0x40]
008db752 call 0x405740
008db757 test al, al
008db759 je 0x8db76a
008db75b lea ecx, [edi + 0x70]
008db75e call 0x405330
008db763 mov byte ptr [edi + 0x84], 1
008db76a mov ecx, edi
008db76c call 0x8dc6e0
008db771 mov eax, dword ptr [edi + 0xc]
008db774 test eax, eax
008db776 jne 0x8db795
008db778 cmp dword ptr [edi + 8], eax
008db77b jne 0x8db7dc
008db77d mov eax, dword ptr [0xbfd65c]
008db782 mov eax, dword ptr [eax + 0x18190]
008db788 mov dword ptr [eax + 0x11ec], 0xa
008db792 mov eax, dword ptr [edi + 0xc]
008db795 cmp eax, 4
008db798 jne 0x8db7dc
008db79a cmp dword ptr [edi + 8], 1
008db79e jne 0x8db7dc
008db7a0 mov eax, dword ptr [0xbfd65c]
008db7a5 mov ecx, dword ptr [eax + 0x18190]
008db7ab cmp byte ptr [ecx], 0
008db7ae je 0x8db7dc
008db7b0 mov eax, dword ptr [eax + 0x1a30dc]
008db7b6 sub eax, dword ptr [ecx + 0x11f0]
008db7bc cmp eax, 4
008db7bf jne 0x8db7ca
008db7c1 mov ecx, edi
008db7c3 call 0x8dc6e0
008db7c8 jmp 0x8db7dc
008db7ca jle 0x8db7dc
008db7cc mov eax, dword ptr [ecx + 4]
008db7cf test byte ptr [eax + 0x44], 1
008db7d3 je 0x8db7dc
008db7d5 mov dword ptr [edi + 0xc], 3
