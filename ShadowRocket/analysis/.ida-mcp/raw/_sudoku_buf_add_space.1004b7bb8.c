// _sudoku_buf_add_space @ 0x1004b7bb8
__int64 __fastcall sudoku_buf_add_space(__int64 a1, unsigned __int64 a2, _QWORD *a3)
{
  int v6; // w0
  unsigned __int64 v7; // x10
  bool v8; // cf
  unsigned __int64 v9; // x10
  __int64 result; // x0

  v6 = sudoku_buf_reserve(a1, a2, a3);
  if ( a1 && v6 )
  {
    if ( (*(_BYTE *)(a1 + 24) & 2) == 0 )
    {
      v7 = *(_QWORD *)(a1 + 8);
      v8 = v7 >= *(_QWORD *)a1;
      v9 = v7 - *(_QWORD *)a1;
      if ( v8 && v9 >= a2 )
      {
        *(_QWORD *)a1 += a2;
        return 1;
      }
    }
    *(_BYTE *)(a1 + 24) |= 2u;
  }
  result = 0;
  if ( a3 )
    *a3 = 0;
  return result;
}
