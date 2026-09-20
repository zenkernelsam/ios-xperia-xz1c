// _wa_sudoku_build_client_hello_payload @ 0x1004b9b4c
__int64 __fastcall wa_sudoku_build_client_hello_payload(
        __int64 *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        unsigned int a5,
        unsigned int a6,
        int a7,
        __int64 a8,
        unsigned __int64 a9)
{
  __int64 result; // x0
  __int64 v17; // x26
  unsigned __int64 v18; // [xsp+0h] [xbp-50h] BYREF

  result = 0;
  if ( a1 && a2 && a3 && a4 )
  {
    v17 = *a1;
    v18 = bswap64(time(0));
    if ( sudoku_buf_cat(a1, &v18, 8)
      && sudoku_buf_cat(a1, a2, 8)
      && sudoku_buf_cat(a1, a3, 16)
      && sudoku_buf_cat(a1, a4, 32)
      && (LODWORD(v18) = bswap32(a5), sudoku_buf_cat(a1, &v18, 4))
      && (!a7 || (LODWORD(v18) = bswap32(a6), sudoku_buf_cat(a1, &v18, 4))) )
    {
      return 1;
    }
    else
    {
      *a1 = v17;
      return 0;
    }
  }
  return result;
}
