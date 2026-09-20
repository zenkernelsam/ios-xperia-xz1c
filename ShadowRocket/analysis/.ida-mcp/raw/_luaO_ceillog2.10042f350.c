// _luaO_ceillog2 @ 0x10042f350
__int64 __fastcall luaO_ceillog2(int a1)
{
  unsigned int v1; // w8
  int v2; // w9
  unsigned int v3; // w10
  unsigned int v4; // w11

  v1 = a1 - 1;
  if ( (unsigned int)(a1 - 1) < 0x100 )
  {
    v2 = 0;
  }
  else
  {
    v2 = 0;
    v3 = a1 - 1;
    do
    {
      v2 += 8;
      v1 = v3 >> 8;
      v4 = HIWORD(v3);
      v3 >>= 8;
    }
    while ( v4 );
  }
  return v2 + (unsigned int)byte_100664718[v1];
}
