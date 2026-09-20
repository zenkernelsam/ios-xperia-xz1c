// _sudoku_buf_ensure @ 0x1004b7a5c
__int64 __fastcall sudoku_buf_ensure(__int64 a1, __int64 a2)
{
  char v3; // w8
  unsigned __int64 v5; // x10
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x9
  unsigned __int64 v8; // x10
  __int64 v9; // x11
  size_t v10; // x11
  size_t v11; // x20
  void *v12; // x0

  if ( !a1 )
    return 0xFFFFFFFFLL;
  if ( (*(_BYTE *)(a1 + 24) & 2) != 0 )
    return 0xFFFFFFFFLL;
  if ( __CFADD__(*(_QWORD *)a1, a2) )
    goto LABEL_5;
  v5 = *(_QWORD *)a1 + a2;
  v6 = *(_QWORD *)(a1 + 8);
  if ( v5 > v6 )
  {
    if ( (*(_BYTE *)(a1 + 24) & 1) == 0 )
    {
      v7 = (v5 + 4095) & 0xFFFFFFFFFFFFF000LL;
      if ( v5 > 0xFFFFFFFFFFFFF000LL )
        v7 = *(_QWORD *)a1 + a2;
      v8 = 2 * v6;
      v9 = v6 + (v6 >> 2);
      if ( __CFADD__(v6, v6 >> 2) )
        v9 = -1;
      if ( v6 >= 0x10000 )
        v8 = v9;
      if ( v8 < 0xFFFFFFFFFFFFF001LL )
        v8 = (v8 + 4095) & 0xFFFFFFFFFFFFF000LL;
      if ( v7 <= v8 )
        v10 = v8;
      else
        v10 = v7;
      if ( v8 <= v6 )
        v11 = v7;
      else
        v11 = v10;
      v12 = realloc(*(void **)(a1 + 16), v11);
      if ( v12 )
      {
        *(_QWORD *)(a1 + 8) = v11;
        *(_QWORD *)(a1 + 16) = v12;
        return 0;
      }
      v3 = *(_BYTE *)(a1 + 24) | 2;
      goto LABEL_6;
    }
LABEL_5:
    v3 = *(_BYTE *)(a1 + 24) | 2;
LABEL_6:
    *(_BYTE *)(a1 + 24) = v3;
    return 0xFFFFFFFFLL;
  }
  return 0;
}
