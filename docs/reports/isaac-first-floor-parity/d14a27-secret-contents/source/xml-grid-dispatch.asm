007acd9b cmp esi, 0xfa0
007acda1 jg 0x7acee2
007acda7 je 0x7aced3
007acdad cmp esi, 0x7cf
007acdb3 jg 0x7ace1f
007acdb5 je 0x7ace10
007acdb7 add esi, 0xfffff893
007acdbd cmp esi, 0x27
007acdc0 ja 0x7acf6f
007acdc6 movzx eax, byte ptr [esi + 0x7ad0e0]
007acdcd jmp dword ptr [eax*4 + 0x7ad0cc]
007acdd4 mov ecx, 0xa
007acdd9 mov esi, edx
007acddb mov dword ptr [ebp - 0x14], ecx
007acdde jmp 0x7acfa9
007acde3 mov ecx, 8
007acde8 mov esi, edx
007acdea mov dword ptr [ebp - 0x14], ecx
007acded jmp 0x7acfa9
007acdf2 mov ecx, 9
007acdf7 mov esi, edx
007acdf9 mov dword ptr [ebp - 0x14], ecx
007acdfc jmp 0x7acfa9
007ace01 mov ecx, 0x18
007ace06 mov esi, edx
007ace08 mov dword ptr [ebp - 0x14], ecx
007ace0b jmp 0x7acfa9
007ace10 mov ecx, 0xf
007ace15 mov esi, edx
007ace17 mov dword ptr [ebp - 0x14], ecx
007ace1a jmp 0x7acfa9
