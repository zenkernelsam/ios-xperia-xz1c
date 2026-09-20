// _wireguard_base64_encode @ 0x1003ab698
bool __fastcall wireguard_base64_encode(__int64 a1, unsigned __int64 a2, __int64 a3, unsigned __int64 *a4)
{
  unsigned __int64 v4; // x8
  unsigned __int64 v5; // x10
  unsigned __int64 v6; // x9
  unsigned __int64 v7; // x15
  unsigned __int64 v8; // x10
  _BYTE *v9; // x11
  unsigned __int64 v10; // x12
  unsigned __int64 v11; // x14
  int v12; // w17
  int v13; // w16
  int v14; // w15
  char v15; // w15
  char v16; // w15

  v4 = (2 * (((a2 + 2) * (unsigned __int128)0xAAAAAAAAAAAAAAABLL) >> 64)) & 0xFFFFFFFFFFFFFFFCLL;
  if ( a2 % 3 )
    v5 = (a2 % 3) ^ 3;
  else
    v5 = 0;
  v6 = *a4;
  if ( *a4 > v4 )
  {
    if ( a2 )
    {
      v7 = 0;
      v8 = v4 - v5;
      v9 = (_BYTE *)(a3 + 1);
      v10 = 3;
      do
      {
        v11 = v7 + 1;
        if ( v7 + 1 >= a2 )
        {
          v12 = 0;
        }
        else
        {
          v12 = *(unsigned __int8 *)(a1 + v11) << 8;
          v11 = v7 + 2;
        }
        if ( v11 >= a2 )
          v13 = 0;
        else
          v13 = *(unsigned __int8 *)(a1 + v11++);
        v14 = *(unsigned __int8 *)(a1 + v7);
        *(v9 - 1) = aAbcdefghijklmn_7[(unsigned __int64)(unsigned int)(v14 << 16) >> 18];
        *v9 = aAbcdefghijklmn_7[((unsigned __int64)(v12 & 0xFF00FFFF | ((unsigned __int8)v14 << 16)) >> 12) & 0x3F];
        if ( v10 - 1 >= v8 )
          v15 = 61;
        else
          v15 = aAbcdefghijklmn_7[((unsigned __int64)(v13 | (unsigned int)v12) >> 6) & 0x3F];
        v9[1] = v15;
        if ( v10 >= v8 )
          v16 = 61;
        else
          v16 = aAbcdefghijklmn_7[v13 & 0x3F];
        v9[2] = v16;
        v9 += 4;
        v10 += 4LL;
        v7 = v11;
      }
      while ( v11 < a2 );
    }
    *(_BYTE *)(a3 + v4) = 0;
    *a4 = v4;
  }
  return v6 > v4;
}
