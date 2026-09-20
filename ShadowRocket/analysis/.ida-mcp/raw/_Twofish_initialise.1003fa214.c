// _Twofish_initialise @ 0x1003fa214
__int64 Twofish_initialise()
{
  char v0; // w9
  int v1; // w10
  unsigned __int8 *v2; // x19
  int *v3; // x8
  __int64 v4; // x9
  unsigned int v5; // w11
  unsigned int v6; // w12
  int v7; // w13
  int v8; // w12
  unsigned int v9; // t1
  unsigned int v10; // w12
  int v11; // w13
  int v12; // w12
  __int64 result; // x0
  unsigned __int64 v14; // x19
  unsigned int v15; // w8
  __int64 v16; // x1
  char v17; // [xsp+0h] [xbp-21A0h] BYREF
  _BYTE v18[4256]; // [xsp+10A0h] [xbp-1100h] BYREF
  _BYTE v19[40]; // [xsp+2140h] [xbp-60h] BYREF

  v0 = 1;
  v1 = 31;
  do
  {
    if ( (2018915346 << v1) & (0x78563412u >> v0) | (0x78563412u >> v1) & (2018915346 << v0) )
      return 4294967290LL;
    ++v0;
    --v1;
  }
  while ( v1 );
  sub_1003FBDBC(&unk_1007FEC5E, &unk_1008032B9);
  v2 = (unsigned __int8 *)&unk_1008033B9;
  sub_1003FBDBC(&unk_1007FEC9E, &unk_1008033B9);
  v3 = (int *)&unk_1008034BC;
  v4 = 256;
  do
  {
    v5 = *(v2 - 256);
    v6 = dword_100659C2C[v5 & 1] ^ (v5 >> 1);
    v7 = dword_100659C2C[v6 & 1] ^ (v6 >> 1) ^ v5;
    v8 = v7 ^ v6;
    v3[256] = (v7 << 16) | (v5 << 24) | (v8 << 8) | v8;
    v3[768] = (v7 << 24) | (v8 << 16) | (v5 << 8) | v7;
    v9 = *v2++;
    v10 = dword_100659C2C[v9 & 1] ^ (v9 >> 1);
    v11 = dword_100659C2C[v10 & 1] ^ (v10 >> 1) ^ v9;
    v12 = v11 ^ v10;
    *v3 = (v11 << 8) | (v12 << 16) | v9 | (v12 << 24);
    v3[512] = (v9 << 16) | (v12 << 8) | v11 | (v12 << 24);
    ++v3;
    --v4;
  }
  while ( v4 );
  byte_1008032B8 = 1;
  result = sub_1003FBE34(&unk_1007FECDE, 16, &unk_1007FECEE, &unk_1007FECFE);
  if ( (result & 0x80000000) == 0 )
  {
    result = sub_1003FBE34(&unk_1007FED0E, 24, &unk_1007FED26, &unk_1007FED36);
    if ( (result & 0x80000000) == 0 )
    {
      result = sub_1003FBE34(&unk_1007FED46, 32, &unk_1007FED66, &unk_1007FED76);
      if ( (result & 0x80000000) == 0 )
      {
        result = sub_1003FBF1C(16, &unk_1007FED86);
        if ( (result & 0x80000000) == 0 )
        {
          result = sub_1003FBF1C(24, &unk_1007FED96);
          if ( (result & 0x80000000) == 0 )
          {
            result = sub_1003FBF1C(32, &unk_1007FEDA6);
            if ( (result & 0x80000000) == 0 )
            {
              memset(v19, 0, 32);
              result = Twofish_prepare_key(v19, 16, v18);
              if ( (result & 0x80000000) == 0 )
              {
                Twofish_encrypt(v18, v19);
                Twofish_encrypt(v18, v19);
                v14 = 31;
                while ( 1 )
                {
                  v19[v14] = 0;
                  result = Twofish_prepare_key(v19, v14, v18);
                  if ( (result & 0x80000000) != 0 )
                    break;
                  v15 = v14 <= 0x18 ? 24 : 32;
                  v16 = v14 <= 0x10 ? 16LL : v15;
                  result = Twofish_prepare_key(v19, v16, &v17);
                  if ( (result & 0x80000000) != 0 )
                    break;
                  if ( memcmp(v18, &v17, 0x10A0u) )
                    return 4294967283LL;
                  if ( --v14 == -1 )
                    return 1;
                }
              }
            }
          }
        }
      }
    }
  }
  return result;
}
