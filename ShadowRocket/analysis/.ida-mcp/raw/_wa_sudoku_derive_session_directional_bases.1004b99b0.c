// _wa_sudoku_derive_session_directional_bases @ 0x1004b99b0 size=0x19c
char *__fastcall wa_sudoku_derive_session_directional_bases(
        const char *a1,
        const void *a2,
        size_t a3,
        _OWORD *a4,
        __int64 a5,
        __int64 a6)
{
  char *v6; // x22
  char *v13; // x0
  CC_LONG v14; // w0
  char v16[32]; // [xsp+0h] [xbp-C0h] BYREF
  char v17[24]; // [xsp+20h] [xbp-A0h] BYREF
  unsigned __int8 macOut[32]; // [xsp+38h] [xbp-88h] BYREF
  unsigned __int8 md[32]; // [xsp+58h] [xbp-68h] BYREF

  v6 = 0;
  strcpy(v17, "sudoku-session-c2s");
  strcpy(v16, "sudoku-session-s2c");
  if ( a3 <= 0xFFFFFFFFFFFFFFEFLL )
  {
    if ( a1 )
    {
      if ( a2 )
      {
        if ( a3 )
        {
          if ( a4 )
          {
            if ( a5 )
            {
              if ( a6 )
              {
                v13 = (char *)malloc(a3 + 16);
                v6 = v13;
                if ( v13 )
                {
                  memcpy(v13, a2, a3);
                  *(_OWORD *)&v6[a3] = *a4;
                  v14 = strlen(a1);
                  CC_SHA256(a1, v14, md);
                  CCHmac(2u, md, 0x20u, v6, a3 + 16, macOut);
                  sodium_memzero(v6, a3 + 16);
                  free(v6);
                  if ( (unsigned int)sub_1004B98B4(a5, macOut, v17, 18) )
                    v6 = (char *)sub_1004B98B4(a6, macOut, v16, 18);
                  else
                    v6 = 0;
                  sodium_memzero(macOut, 0x20u);
                  sodium_memzero(md, 0x20u);
                }
              }
            }
          }
        }
      }
    }
  }
  return v6;
}