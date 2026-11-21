00750a4a mov eax, dword ptr [edi + 0x160]
00750a50 and eax, 0x80
00750a55 or eax, 0
00750a58 je 0x750a77
00750a5a movss xmm0, dword ptr [edi + 0x304]
00750a62 call 0x4228f0
00750a67 mulss xmm0, dword ptr [edi + 0x2c4]
00750a6f movss dword ptr [edi + 0x2c4], xmm0
