// _wa_sudoku_mux_write_frame @ 0x1004bd344
__int64 __fastcall wa_sudoku_mux_write_frame(__int64 *a1, int a2, int a3, __int64 a4, size_t a5)
{
  char v5; // w21
  __int64 v6; // x23
  __int64 v10; // x24
  _BYTE *v11; // x8
  void *v13; // [xsp+8h] [xbp-48h] BYREF
  const void *v14; // [xsp+10h] [xbp-40h] BYREF
  _BYTE *v15; // [xsp+18h] [xbp-38h] BYREF

  v13 = 0;
  if ( !a1 )
    return 0;
  v5 = a2;
  v6 = 0;
  if ( (unsigned int)(a2 - 5) >= 0xFFFFFFFC && a5 <= 0x40000 )
  {
    if ( !a4 && a5 )
      return 0;
    v10 = *a1;
    if ( (unsigned int)sub_1004BA52C(a4, a5, a1, &v14, &v13)
      && (unsigned int)sub_1004BD468(a1, a5 + 9)
      && (unsigned int)sudoku_buf_add_space(a1, a5 + 9, &v15) )
    {
      v11 = v15;
      *v15 = v5;
      v11[1] = HIBYTE(a3);
      v11[2] = BYTE2(a3);
      v11[3] = BYTE1(a3);
      v11[4] = a3;
      v11[5] = 0;
      v11[6] = BYTE2(a5);
      v11[7] = BYTE1(a5);
      v11[8] = a5;
      if ( a5 )
        memcpy(v15 + 9, v14, a5);
      v6 = 1;
    }
    else
    {
      v6 = 0;
      *a1 = v10;
    }
    free(v13);
  }
  return v6;
}
