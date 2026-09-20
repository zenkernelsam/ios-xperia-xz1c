// _jv_number_with_literal @ 0x1003c22ac
__int64 __fastcall jv_number_with_literal(char *a1)
{
  int v2; // w0
  __int64 v3; // x19
  __int64 v4; // x21

  v2 = strlen(a1);
  v3 = jv_mem_alloc((((2863311531u * (unsigned __int64)(unsigned int)(v2 + 2)) >> 32) & 0xFFFFFFFE) + 40);
  *(_DWORD *)v3 = 1;
  *(_QWORD *)(v3 + 8) = 0x7FF8000000000000LL;
  *(_QWORD *)(v3 + 16) = 0;
  v4 = sub_1003C2578();
  decContextClearStatus(v4, 1);
  decNumberFromString(v3 + 24, (unsigned __int8 *)a1, v4);
  if ( (*(_BYTE *)(v4 + 20) & 1) != 0 )
    goto LABEL_5;
  if ( (*(_BYTE *)(v3 + 32) & 0x30) == 0 )
    return 148;
  if ( *(int *)(v3 + 24) > 1 || *(_WORD *)(v3 + 34) )
  {
LABEL_5:
    jv_mem_free((void *)v3);
    return 0;
  }
  jv_mem_free((void *)v3);
  return 4;
}
