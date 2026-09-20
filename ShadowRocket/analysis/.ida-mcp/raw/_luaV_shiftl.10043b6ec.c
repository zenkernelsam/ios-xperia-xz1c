// _luaV_shiftl @ 0x10043b6ec
unsigned __int64 __fastcall luaV_shiftl(unsigned __int64 a1, __int64 a2)
{
  __int64 v2; // x8
  unsigned __int64 v3; // x9

  v2 = a1 << a2;
  if ( (unsigned __int64)a2 > 0x3F )
    v2 = 0;
  v3 = a1 >> -(char)a2;
  if ( (unsigned __int64)a2 < 0xFFFFFFFFFFFFFFC1LL )
    v3 = 0;
  if ( a2 < 0 )
    return v3;
  else
    return v2;
}
