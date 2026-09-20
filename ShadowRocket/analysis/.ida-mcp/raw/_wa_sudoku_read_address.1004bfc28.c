// _wa_sudoku_read_address @ 0x1004bfc28
__int64 __fastcall wa_sudoku_read_address(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        _BYTE *a3,
        _QWORD *a4,
        __int64 *a5,
        _WORD *a6,
        unsigned __int64 *a7)
{
  __int64 v7; // x8
  int v8; // w8
  __int64 v9; // x9
  __int64 v10; // x10
  unsigned __int64 v11; // x11

  v7 = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 && a5 && a6 && a7 )
  {
    *a3 = 0;
    *a4 = 0;
    *a5 = 0;
    *a6 = 0;
    *a7 = 0;
    if ( a2 )
    {
      v8 = *a1;
      if ( v8 == 1 )
      {
        v9 = 4;
        v10 = *a1;
        goto LABEL_17;
      }
      if ( v8 != 3 )
      {
        if ( v8 == 4 )
        {
          v9 = 16;
          v10 = 1;
          goto LABEL_17;
        }
        return 0xFFFFFFFFLL;
      }
      if ( a2 != 1 )
      {
        v9 = a1[1];
        if ( !a1[1] )
          return 0xFFFFFFFFLL;
        v10 = 2;
LABEL_17:
        v11 = v9 + v10 + 2;
        if ( v11 <= a2 )
        {
          *a3 = v8;
          *a4 = &a1[v10];
          *a5 = v9;
          *a6 = bswap32(*(unsigned __int16 *)&a1[v9 + v10]) >> 16;
          *a7 = v11;
          return 1;
        }
      }
    }
    return 0;
  }
  return v7;
}
