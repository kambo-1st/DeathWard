0072c43b cmp byte ptr [ebp + 0x10], 0
0072c43f je 0x72e057
0072c445 mov dword ptr [ebp - 0x30], 0
0072c44c nop dword ptr [eax]
0072c450 mov edx, dword ptr [edi]
0072c452 test edx, edx
0072c454 jne 0x72c46c
0072c456 push 0xb4d6c4
0072c45b push 3
0072c45d call 0x95e330
0072c462 mov edx, dword ptr [edi]
0072c464 add esp, 8
0072c467 test edx, edx
0072c469 jne 0x72c46c
0072c46b int3
0072c46c mov ecx, dword ptr [edi + 4]
0072c46f mov eax, edx
0072c471 shr eax, cl
0072c473 mov ecx, dword ptr [edi + 8]
0072c476 xor eax, edx
0072c478 mov edx, eax
0072c47a shl edx, cl
0072c47c mov ecx, dword ptr [edi + 0xc]
0072c47f xor edx, eax
0072c481 mov eax, edx
0072c483 shr eax, cl
0072c485 xor eax, edx
0072c487 push eax
0072c488 push 0
0072c48a push esi
0072c48b push 0xc02fec
0072c490 push 0
0072c492 push 0
0072c494 push ecx
0072c495 mov ecx, dword ptr [0xbfd65c]
0072c49b mov dword ptr [edi], eax
0072c49d lea eax, [esi + 0x294]
0072c4a3 mov dword ptr [esp], 0x42200000
0072c4aa push eax
0072c4ab mov ecx, dword ptr [ecx + 0x18190]
0072c4b1 lea eax, [ebp - 0x18]
0072c4b4 push eax
0072c4b5 call 0x7cf240
0072c4ba mov ecx, dword ptr [0xbfd65c]
0072c4c0 push eax
0072c4c1 push 0x1e
0072c4c3 push 5
0072c4c5 call 0x422e20
0072c4ca mov ecx, dword ptr [ebp - 0x30]
0072c4cd mov dword ptr [eax + 0x4a0], ecx
0072c4d3 inc ecx
0072c4d4 mov dword ptr [ebp - 0x30], ecx
0072c4d7 cmp ecx, 2
0072c4da jl 0x72c450
0072c4e0 jmp 0x72e057
