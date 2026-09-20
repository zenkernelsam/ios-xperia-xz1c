// _wa_sudoku_read_kip_message @ 0x1004c0048
__int64 __fastcall wa_sudoku_read_kip_message(
        __int64 a1,
        unsigned __int64 a2,
        _BYTE *a3,
        _QWORD *a4,
        _QWORD *a5,
        _QWORD *a6)
{
  __int64 result; // x0
  __int64 v8; // x9
  __int64 v9; // x8

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 && a5 && a6 )
  {
    *a4 = 0;
    *a5 = 0;
    *a6 = 0;
    if ( a2 < 6 )
      return 0;
    if ( *(_BYTE *)a1 == 107 && *(_BYTE *)(a1 + 1) == 105 && *(_BYTE *)(a1 + 2) == 112 )
    {
      v8 = __rev16(*(unsigned __int16 *)(a1 + 4));
      if ( v8 + 6 > a2 )
        return 0;
      *a3 = *(_BYTE *)(a1 + 3);
      v9 = a1 + 6;
      if ( !v8 )
        v9 = 0;
      *a4 = v9;
      *a5 = v8;
      *a6 = v8 + 6;
      return 1;
    }
  }
  return result;
}
