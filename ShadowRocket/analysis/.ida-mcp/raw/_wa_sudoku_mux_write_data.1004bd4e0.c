// _wa_sudoku_mux_write_data @ 0x1004bd4e0
__int64 __fastcall wa_sudoku_mux_write_data(__int64 result, int a2, __int64 a3, unsigned __int64 a4)
{
  __int64 *v6; // x20
  unsigned __int64 v7; // x22
  __int64 v8; // x23
  unsigned __int64 v9; // x24
  __int64 v10; // x25
  size_t v11; // x22
  void *v12; // [xsp+0h] [xbp-50h] BYREF
  __int64 v13; // [xsp+8h] [xbp-48h] BYREF

  v12 = 0;
  if ( result )
  {
    v6 = (__int64 *)result;
    if ( a3 || !a4 )
    {
      if ( !a4 )
        return wa_sudoku_mux_write_frame((__int64 *)result, 2, a2, 0, 0);
      v7 = (a4 - 1) >> 17;
      if ( v7 < ~a4 / 9 )
      {
        v8 = *(_QWORD *)result;
        if ( (unsigned int)sub_1004BA52C(a3, a4, result, &v13, &v12) )
        {
          if ( (unsigned int)sub_1004BD468(v6, a4 + 9 * v7 + 9) )
          {
            v9 = 0;
            v10 = v13;
            while ( 1 )
            {
              v11 = a4 - v9 >= 0x20000 ? 0x20000LL : a4 - v9;
              if ( !(unsigned int)wa_sudoku_mux_write_frame(v6, 2, a2, v10 + v9, v11) )
                break;
              v9 += v11;
              if ( v9 >= a4 )
              {
                free(v12);
                return 1;
              }
            }
            *v6 = v8;
          }
        }
      }
      free(v12);
    }
    return 0;
  }
  return result;
}
