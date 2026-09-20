// _ZSTD_crossEntropyCost @ 0x1004df094
unsigned __int64 __fastcall ZSTD_crossEntropyCost(unsigned __int16 *a1, char a2, int *a3, int a4)
{
  unsigned __int64 v4; // x8
  __int64 v5; // x10
  __int16 v6; // w13
  int v7; // t1
  int v8; // t1

  v4 = 0;
  if ( (unsigned int)(a4 + 1) > 1 )
    v5 = (unsigned int)(a4 + 1);
  else
    v5 = 1;
  do
  {
    v7 = *a1++;
    v6 = v7;
    if ( v7 == 0xFFFF )
      v6 = 1;
    v8 = *a3++;
    v4 += (unsigned int)(dword_100674B60[v6 << (8 - a2)] * v8);
    --v5;
  }
  while ( v5 );
  return v4 >> 8;
}
