// _control_ts2021_client_encrypt @ 0x10039b004
unsigned __int64 __fastcall control_ts2021_client_encrypt(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        _BYTE *a4,
        unsigned __int64 a5)
{
  unsigned __int64 v5; // x19
  __int64 v7; // x8
  int v9; // [xsp+Ch] [xbp-24h] BYREF
  char v10; // [xsp+10h] [xbp-20h]
  char v11; // [xsp+11h] [xbp-1Fh]
  char v12; // [xsp+12h] [xbp-1Eh]
  char v13; // [xsp+13h] [xbp-1Dh]
  char v14; // [xsp+14h] [xbp-1Ch]
  char v15; // [xsp+15h] [xbp-1Bh]
  char v16; // [xsp+16h] [xbp-1Ah]
  char v17; // [xsp+17h] [xbp-19h]

  v5 = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      if ( a4 )
      {
        v5 = 0;
        if ( a3 <= 0xFFEC && *(_DWORD *)a1 == 2 )
        {
          v5 = a3 + 19;
          if ( a3 + 19 <= a5 )
          {
            *a4 = 4;
            a4[2] = a3 + 16;
            a4[1] = (unsigned __int16)(a3 + 16) >> 8;
            v7 = *(_QWORD *)(a1 + 168);
            v9 = 0;
            v16 = BYTE1(v7);
            v17 = v7;
            v15 = BYTE2(v7);
            v14 = BYTE3(v7);
            v13 = BYTE4(v7);
            v12 = BYTE5(v7);
            v11 = BYTE6(v7);
            v10 = HIBYTE(v7);
            sub_10039B118(a4 + 3, a2, a3, 0, 0, &v9, a1 + 102);
            ++*(_QWORD *)(a1 + 168);
          }
          else
          {
            return 0;
          }
        }
      }
    }
  }
  return v5;
}
