// _luaO_int2fb @ 0x10042f2c0
__int64 __fastcall luaO_int2fb(__int64 result)
{
  int v1; // w8
  unsigned int v2; // w9
  unsigned int v3; // w9
  bool v4; // cc

  if ( (unsigned int)result >= 8 )
  {
    if ( (unsigned int)result < 0x80 )
    {
      v1 = 0;
    }
    else
    {
      v1 = 0;
      do
      {
        v2 = result + 15;
        LODWORD(result) = (unsigned int)(result + 15) >> 4;
        v1 += 4;
      }
      while ( v2 > 0x7FF );
    }
    if ( (unsigned int)result < 0x10 )
    {
      v3 = result;
    }
    else
    {
      do
      {
        v3 = (unsigned int)(result + 1) >> 1;
        ++v1;
        v4 = (unsigned int)result > 0x1E;
        LODWORD(result) = v3;
      }
      while ( v4 );
    }
    return (8 * v1 + 8) | (v3 - 8);
  }
  return result;
}
