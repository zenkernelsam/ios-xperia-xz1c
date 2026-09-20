// _ZSTD_fseBitCost @ 0x1004df000
__int64 __fastcall ZSTD_fseBitCost(unsigned __int16 *a1, unsigned int *a2, unsigned int a3)
{
  int v3; // w8
  __int64 v4; // x13
  unsigned __int64 v6; // x9
  __int64 v7; // x12
  unsigned __int16 *v8; // x13
  unsigned int v9; // w15
  unsigned int v10; // t1
  unsigned int v11; // w14
  unsigned int v12; // t1
  unsigned int v13; // w15

  v3 = *a1;
  if ( *a1 )
    v4 = 1 << (v3 - 1);
  else
    v4 = 1;
  if ( a1[1] < a3 )
    return -1;
  v6 = 0;
  v7 = a3 + 1;
  v8 = &a1[2 * v4 + 4];
  do
  {
    v10 = *(_DWORD *)v8;
    v8 += 4;
    v9 = v10;
    v12 = *a2++;
    v11 = v12;
    if ( v12 )
    {
      v13 = ((HIWORD(v9) + 1) << 8) - ((((HIWORD(v9) + 1) << 24) - ((v9 + (1 << v3)) << 8)) >> v3);
      if ( v13 >= (v3 << 8) + 256 )
        return -1;
      v6 += v11 * (unsigned __int64)v13;
    }
    --v7;
  }
  while ( v7 );
  return v6 >> 8;
}
