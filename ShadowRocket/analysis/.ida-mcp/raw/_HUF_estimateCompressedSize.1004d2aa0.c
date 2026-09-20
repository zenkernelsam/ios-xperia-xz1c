// _HUF_estimateCompressedSize @ 0x1004d2aa0
unsigned __int64 __fastcall HUF_estimateCompressedSize(__int64 a1, unsigned int *a2, int a3)
{
  unsigned __int64 v3; // x8
  unsigned __int8 *v4; // x9
  __int64 v5; // x10
  unsigned int v6; // w11
  unsigned int v7; // t1
  unsigned int v8; // t1

  if ( a3 < 0 )
    return 0;
  v3 = 0;
  v4 = (unsigned __int8 *)(a1 + 8);
  v5 = (unsigned int)(a3 + 1);
  do
  {
    v7 = *v4;
    v4 += 8;
    v6 = v7;
    v8 = *a2++;
    v3 += v6 * (unsigned __int64)v8;
    --v5;
  }
  while ( v5 );
  return v3 >> 3;
}
