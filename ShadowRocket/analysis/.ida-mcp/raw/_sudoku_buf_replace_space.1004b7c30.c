// _sudoku_buf_replace_space @ 0x1004b7c30
__int64 __fastcall sudoku_buf_replace_space(__int64 a1, unsigned __int64 a2, _QWORD *a3)
{
  char v4; // w8
  __int64 v5; // x20
  __int64 result; // x0

  if ( !a3 )
  {
    if ( a1 )
    {
      v4 = *(_BYTE *)(a1 + 24);
LABEL_9:
      *(_BYTE *)(a1 + 24) = v4 | 2;
      return 0;
    }
    return 0;
  }
  *a3 = 0;
  if ( !a1 )
    return 0;
  v4 = *(_BYTE *)(a1 + 24);
  if ( (v4 & 2) != 0 )
    goto LABEL_9;
  v5 = *(_QWORD *)a1;
  if ( *(_QWORD *)a1 > *(_QWORD *)(a1 + 8) )
    goto LABEL_9;
  *(_QWORD *)a1 = 0;
  result = sudoku_buf_add_space(a1, a2, a3);
  if ( (_DWORD)result )
    return 1;
  *(_QWORD *)a1 = v5;
  return result;
}
