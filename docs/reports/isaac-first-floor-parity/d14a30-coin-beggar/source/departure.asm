0063e5fb cmp eax, 4
0063e5fe jne 0x63e643
0063e600 cmp dword ptr [edi + 0x2c], 0x10
0063e604 je 0x63e643
0063e606 push 0xb4102c
0063e60b lea ecx, [edi + 0x3c]
0063e60e mov dword ptr [edi + 0x180], 0
0063e618 call 0x4060f0
0063e61d test al, al
0063e61f je 0x63e62b
0063e621 mov dword ptr [edi + 0x150], 0
0063e62b push 0xa081d4
0063e630 lea ecx, [edi + 0x3c]
0063e633 call 0x4056c0
0063e638 test al, al
0063e63a je 0x63e643
0063e63c mov eax, dword ptr [edi]
0063e63e mov ecx, edi
0063e640 call dword ptr [eax + 0x28]
