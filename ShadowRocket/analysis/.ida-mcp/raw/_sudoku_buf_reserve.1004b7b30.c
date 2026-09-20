// _sudoku_buf_reserve @ 0x1004b7b30
__int64 __fastcall sudoku_buf_reserve(__int64 a1, __int64 a2, _QWORD *a3)
{
  __int64 v6; // x8

  if ( !a3 )
  {
    if ( a1 )
      goto LABEL_8;
    return 0;
  }
  *a3 = 0;
  if ( !a1 )
    return 0;
  if ( (unsigned int)sudoku_buf_ensure(a1, a2) )
  {
LABEL_8:
    *(_BYTE *)(a1 + 24) |= 2u;
    return 0;
  }
  v6 = *(_QWORD *)(a1 + 16);
  if ( a2 )
  {
    if ( !v6 )
      goto LABEL_8;
    goto LABEL_11;
  }
  if ( v6 )
LABEL_11:
    v6 += *(_QWORD *)a1;
  *a3 = v6;
  return 1;
}
