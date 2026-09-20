// _wa_sudoku_derive_psk_directional_bases @ 0x1004b97b8
__int64 wa_sudoku_derive_psk_directional_bases(const char *a1, __int64 a2, __int64 a3, __int64 a4, ...)
{
  __int64 v4; // x20
  CC_LONG v8; // w0
  char v10[16]; // [xsp+8h] [xbp-68h] BYREF
  char v11[16]; // [xsp+18h] [xbp-58h] BYREF
  unsigned __int8 md[32]; // [xsp+28h] [xbp-48h] BYREF

  v4 = 0;
  strcpy(v11, "sudoku-psk-c2s");
  strcpy(v10, "sudoku-psk-s2c");
  if ( a1 && a2 && a3 )
  {
    v8 = strlen(a1);
    CC_SHA256(a1, v8, md);
    if ( (unsigned int)sub_1004B98B4(a2, md, v11, 14) )
      v4 = sub_1004B98B4(a3, md, v10, 14);
    else
      v4 = 0;
    sodium_memzero((__int64)md, 0x20u);
  }
  return v4;
}
