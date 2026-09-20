// _disco_parse_message @ 0x10039c198
__int64 __fastcall disco_parse_message(unsigned __int8 *a1, unsigned __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  unsigned __int64 v4; // x9
  int v5; // w10
  int v7; // w8
  unsigned int v8; // w9
  __int128 v9; // q1
  __int128 v10; // q1
  bool v11; // zf
  unsigned __int64 v12; // x9
  __int64 v13; // x8
  _OWORD *v14; // x9
  _WORD *v15; // x10
  unsigned __int8 *v16; // x11
  __int64 v17; // x12
  __int64 v18; // x8
  __int128 v19; // q0
  __int64 v20; // x8
  __int128 v21; // q0
  __int128 v22; // q0
  unsigned int v23; // w8

  v3 = 0;
  v4 = a2 - 2;
  if ( a2 < 2 || !a1 || !a3 )
    return v3;
  *(_OWORD *)(a3 + 272) = 0u;
  *(_OWORD *)(a3 + 288) = 0u;
  *(_OWORD *)(a3 + 240) = 0u;
  *(_OWORD *)(a3 + 256) = 0u;
  *(_OWORD *)(a3 + 208) = 0u;
  *(_OWORD *)(a3 + 224) = 0u;
  *(_OWORD *)(a3 + 176) = 0u;
  *(_OWORD *)(a3 + 192) = 0u;
  *(_OWORD *)(a3 + 144) = 0u;
  *(_OWORD *)(a3 + 160) = 0u;
  *(_OWORD *)(a3 + 112) = 0u;
  *(_OWORD *)(a3 + 128) = 0u;
  *(_OWORD *)(a3 + 80) = 0u;
  *(_OWORD *)(a3 + 96) = 0u;
  *(_OWORD *)(a3 + 48) = 0u;
  *(_OWORD *)(a3 + 64) = 0u;
  *(_OWORD *)(a3 + 16) = 0u;
  *(_OWORD *)(a3 + 32) = 0u;
  *(_OWORD *)a3 = 0u;
  v5 = *a1;
  *(_BYTE *)a3 = v5;
  v3 = a1[1];
  *(_BYTE *)(a3 + 1) = v3;
  if ( (_DWORD)v3 )
    return 0;
  if ( v5 <= 3 )
  {
    switch ( v5 )
    {
      case 1:
        if ( v4 < 0xC )
          return 0;
        v18 = *(_QWORD *)(a1 + 2);
        *(_DWORD *)(a3 + 16) = *(_DWORD *)(a1 + 10);
        *(_QWORD *)(a3 + 8) = v18;
        if ( v4 >= 0x2C )
        {
          v19 = *(_OWORD *)(a1 + 14);
          *(_OWORD *)(a3 + 36) = *(_OWORD *)(a1 + 30);
          *(_OWORD *)(a3 + 20) = v19;
          v3 = 1;
          *(_BYTE *)(a3 + 52) = 1;
          *(_DWORD *)(a3 + 56) = a2 - 46;
          return v3;
        }
        *(_BYTE *)(a3 + 52) = 0;
        *(_DWORD *)(a3 + 56) = a2 - 14;
        break;
      case 2:
        if ( v4 < 0x1E )
          return 0;
        v20 = *(_QWORD *)(a1 + 2);
        *(_DWORD *)(a3 + 16) = *(_DWORD *)(a1 + 10);
        *(_QWORD *)(a3 + 8) = v20;
        *(_OWORD *)(a3 + 20) = *(_OWORD *)(a1 + 14);
        *(_WORD *)(a3 + 36) = bswap32(*((unsigned __int16 *)a1 + 15)) >> 16;
        break;
      case 3:
        v12 = v4 / 0x12;
        if ( (int)v12 >= 16 )
          LODWORD(v13) = 16;
        else
          LODWORD(v13) = v12;
        *(_DWORD *)(a3 + 296) = v13;
        if ( (int)v12 >= 1 )
        {
          v14 = (_OWORD *)(a3 + 8);
          v15 = (_WORD *)(a3 + 264);
          if ( (int)v13 <= 1 )
            v13 = 1;
          else
            v13 = (unsigned int)v13;
          v16 = a1 + 19;
          v17 = v13 + 8LL * (unsigned int)v13;
          do
          {
            *v14++ = *(_OWORD *)(v16 - 17);
            *v15++ = bswap32(*(unsigned __int16 *)(v16 - 1)) >> 16;
            v16 += 18;
            v3 = 1;
            v17 -= 9;
          }
          while ( v17 );
          return v3;
        }
        break;
      default:
        return v3;
    }
    return 1;
  }
  if ( v5 < 7 )
  {
    if ( v4 >= 0x48 )
    {
      v7 = a1[2];
      *(_DWORD *)(a3 + 8) = _byteswap_ulong(*(_DWORD *)(a1 + 2));
      v8 = bswap32(*(_DWORD *)(a1 + 6));
      *(_DWORD *)(a3 + 12) = v8;
      v9 = *(_OWORD *)(a1 + 26);
      *(_OWORD *)(a3 + 16) = *(_OWORD *)(a1 + 10);
      *(_OWORD *)(a3 + 32) = v9;
      v10 = *(_OWORD *)(a1 + 58);
      *(_OWORD *)(a3 + 48) = *(_OWORD *)(a1 + 42);
      *(_OWORD *)(a3 + 64) = v10;
      if ( v7 )
        v11 = 1;
      else
        v11 = v8 == 0;
      return !v11;
    }
    return 0;
  }
  if ( v5 == 7 )
    return sub_10039C408(a1 + 2, a2 - 2, a3 + 8);
  if ( v5 == 8 )
  {
    if ( v4 >= 0x44 )
    {
      v21 = *(_OWORD *)(a1 + 2);
      *(_OWORD *)(a3 + 24) = *(_OWORD *)(a1 + 18);
      *(_OWORD *)(a3 + 8) = v21;
      v22 = *(_OWORD *)(a1 + 34);
      *(_OWORD *)(a3 + 56) = *(_OWORD *)(a1 + 50);
      *(_OWORD *)(a3 + 40) = v22;
      v23 = bswap32(*(_DWORD *)(a1 + 66));
      *(_DWORD *)(a3 + 72) = v23;
      v11 = v23 == 0;
      return !v11;
    }
    return 0;
  }
  if ( v5 != 9 )
    return v3;
  if ( v4 < 4 )
    return 0;
  v3 = bswap32(*(_DWORD *)(a1 + 2));
  *(_DWORD *)(a3 + 8) = v3;
  if ( !(_DWORD)v3 )
    return v3;
  return sub_10039C408(a1 + 6, a2 - 6, a3 + 16);
}
