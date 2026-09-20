// _masque_varint_encode @ 0x10044aaec
__int64 __fastcall masque_varint_encode(_BYTE *a1, unsigned __int64 a2, unsigned __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x11

  v3 = 0;
  v4 = 1;
  v5 = 2;
  v6 = 4;
  if ( a3 >> 30 )
    v6 = 8LL * (a3 >> 62 == 0);
  if ( a3 >= 0x4000 )
    v5 = v6;
  if ( a3 >= 0x40 )
    v4 = v5;
  if ( a1 && v4 - 1 < a2 )
  {
    v3 = 0;
    if ( v4 > 3 )
    {
      if ( v4 == 4 )
      {
        *a1 = BYTE3(a3) & 0x3F | 0x80;
        a1[1] = BYTE2(a3);
        a1[2] = BYTE1(a3);
        a1[3] = a3;
        return 4;
      }
      else if ( v4 == 8 )
      {
        *a1 = HIBYTE(a3) | 0xC0;
        a1[1] = BYTE6(a3);
        a1[2] = BYTE5(a3);
        a1[3] = BYTE4(a3);
        a1[4] = BYTE3(a3);
        a1[5] = BYTE2(a3);
        a1[6] = BYTE1(a3);
        v3 = 8;
        a1[7] = a3;
      }
    }
    else if ( v4 == 1 )
    {
      *a1 = a3;
      return 1;
    }
    else if ( v4 == 2 )
    {
      *a1 = BYTE1(a3) & 0x3F | 0x40;
      a1[1] = a3;
      return 2;
    }
  }
  return v3;
}
