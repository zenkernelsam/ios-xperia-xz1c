// _wa_sudoku_mux_read_frame @ 0x1004bd628
__int64 __fastcall wa_sudoku_mux_read_frame(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        _BYTE *a3,
        _DWORD *a4,
        _QWORD *a5,
        _QWORD *a6,
        _QWORD *a7)
{
  __int64 result; // x0
  int v9; // w10
  __int64 v10; // x9

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 && a5 && a6 && a7 )
  {
    *a3 = 0;
    *a4 = 0;
    *a5 = 0;
    *a6 = 0;
    *a7 = 0;
    if ( a2 < 9 )
      return 0;
    v9 = *a1;
    if ( (unsigned int)(v9 - 5) >= 0xFFFFFFFC )
    {
      v10 = bswap32(*(_DWORD *)(a1 + 5));
      if ( (unsigned int)v10 <= 0x40000 )
      {
        if ( a2 - 9 < (unsigned int)v10 )
          return 0;
        *a3 = v9;
        *a4 = bswap32(*(_DWORD *)(a1 + 1));
        *a5 = a1 + 9;
        *a6 = v10;
        *a7 = (unsigned int)(v10 + 9);
        return 1;
      }
    }
  }
  return result;
}
