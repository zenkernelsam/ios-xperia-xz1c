// _obfs_adler32 @ 0x1004a04b0
__int64 __fastcall obfs_adler32(unsigned __int8 *a1, unsigned int a2)
{
  unsigned int v2; // w8
  unsigned int v3; // w9
  __int64 i; // x14
  __int64 v5; // x10
  int v6; // t1

  if ( a2 >> 4 < 0x15B )
  {
    v2 = 0;
    v3 = 1;
    if ( !a2 )
      return v3 | (v2 << 16);
    goto LABEL_9;
  }
  v2 = 0;
  v3 = 1;
  do
  {
    for ( i = 0; i != 5552; ++i )
    {
      v3 += a1[i];
      v2 += v3;
    }
    v3 %= 0xFFF1u;
    v2 %= 0xFFF1u;
    a1 += 5552;
    a2 -= 5552;
  }
  while ( a2 >> 4 > 0x15A );
  if ( a2 )
  {
LABEL_9:
    v5 = a2;
    do
    {
      v6 = *a1++;
      v3 += v6;
      v2 += v3;
      --v5;
    }
    while ( v5 );
    v3 %= 0xFFF1u;
    v2 %= 0xFFF1u;
  }
  return v3 | (v2 << 16);
}
