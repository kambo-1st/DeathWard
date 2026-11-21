00704a50 push ebp
00704a51 mov ebp, esp
00704a53 and esp, 0xfffffff8
00704a56 push esi
00704a57 push edi
00704a58 mov edi, ecx
00704a5a xor eax, eax
00704a5c cmp dword ptr [edi + 0x698], eax
00704a62 jbe 0x704a87
00704a64 mov ecx, dword ptr [edi + 0x68c]
00704a6a mov edx, eax
00704a6c shr edx, 5
00704a6f lea esi, [ecx + edx*4]
00704a72 mov edx, eax
00704a74 mov ecx, dword ptr [esi]
00704a76 and edx, 0x1f
00704a79 btr ecx, edx
00704a7c inc eax
00704a7d mov dword ptr [esi], ecx
00704a7f cmp eax, dword ptr [edi + 0x698]
00704a85 jb 0x704a64
00704a87 pop edi
00704a88 pop esi
00704a89 mov esp, ebp
00704a8b pop ebp
00704a8c ret
