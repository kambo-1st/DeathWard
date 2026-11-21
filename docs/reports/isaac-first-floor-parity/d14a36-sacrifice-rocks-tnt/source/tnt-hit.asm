006ee720 push ebp
006ee721 mov ebp, esp
006ee723 push esi
006ee724 push edi
006ee725 mov edi, ecx
006ee727 call 0x6c3d90
006ee72c xor edx, edx
006ee72e mov ecx, 3
006ee733 div ecx
006ee735 lea esi, [ecx + 1]
006ee738 test edx, edx
006ee73a jne 0x6ee749
006ee73c mov eax, dword ptr [ebp + 8]
006ee73f mov ecx, esi
006ee741 inc eax
006ee742 cmp eax, esi
006ee744 cmovl ecx, eax
006ee747 jmp 0x6ee74c
006ee749 mov ecx, dword ptr [ebp + 8]
006ee74c test ecx, ecx
006ee74e jle 0x6ee76b
006ee750 mov eax, dword ptr [edi + 0xc]
006ee753 cmp eax, 4
006ee756 jge 0x6ee76b
006ee758 add eax, ecx
006ee75a cmp eax, 4
006ee75d cmovl esi, eax
006ee760 mov al, 1
006ee762 mov dword ptr [edi + 0xc], esi
006ee765 pop edi
006ee766 pop esi
006ee767 pop ebp
006ee768 ret 4
006ee76b pop edi
006ee76c xor al, al
006ee76e pop esi
006ee76f pop ebp
