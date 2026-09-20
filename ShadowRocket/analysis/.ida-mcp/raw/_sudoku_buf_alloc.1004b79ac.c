// _sudoku_buf_alloc @ 0x1004b79ac
__int64 __fastcall sudoku_buf_alloc(__int64 result, size_t a2)
{
  __int64 v3; // x19

  if ( result )
  {
    v3 = result;
    if ( (*(_BYTE *)(result + 24) & 1) == 0 )
      free(*(void **)(result + 16));
    *(_OWORD *)v3 = 0u;
    *(_OWORD *)(v3 + 16) = 0u;
    if ( !a2 )
      return 1;
    result = (__int64)malloc(a2);
    *(_QWORD *)(v3 + 16) = result;
    if ( result )
    {
      *(_QWORD *)(v3 + 8) = a2;
      return 1;
    }
    *(_BYTE *)(v3 + 24) |= 2u;
  }
  return result;
}
