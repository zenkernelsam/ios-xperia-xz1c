// _luaO_utf8esc @ 0x10042f948
__int64 __fastcall luaO_utf8esc(__int64 a1, unsigned __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  _BYTE *v4; // x11
  unsigned __int64 v5; // x10
  __int64 v6; // x9

  if ( a2 >= 0x80 )
  {
    v4 = (_BYTE *)(a1 + 7);
    LODWORD(v5) = 63;
    v6 = 0x700000000LL;
    LODWORD(v2) = 1;
    do
    {
      *v4-- = a2 & 0x3F | 0x80;
      a2 >>= 6;
      v5 = (unsigned int)v5 >> 1;
      v6 -= 0x100000000LL;
      v2 = (unsigned int)(v2 + 1);
    }
    while ( a2 > v5 );
    LOBYTE(a2) = a2 | (2 * ~(_BYTE)v5);
    v3 = v6 >> 32;
  }
  else
  {
    v2 = 1;
    v3 = 7;
  }
  *(_BYTE *)(a1 + v3) = a2;
  return v2;
}
