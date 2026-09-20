// _sudoku_buf_free @ 0x1004b7a14
double __fastcall sudoku_buf_free(__int64 a1)
{
  double result; // d0

  if ( a1 )
  {
    if ( (*(_BYTE *)(a1 + 24) & 1) == 0 )
      free(*(void **)(a1 + 16));
    *(_OWORD *)a1 = 0u;
    *(_OWORD *)(a1 + 16) = 0u;
    return 0.0;
  }
  return result;
}
