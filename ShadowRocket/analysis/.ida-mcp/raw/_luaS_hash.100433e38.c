// _luaS_hash @ 0x100433e38
__int64 __fastcall luaS_hash(__int64 a1, unsigned __int64 a2, int a3)
{
  __int64 result; // x0
  unsigned __int64 v5; // x9
  unsigned __int64 v6; // x10
  __int64 v7; // x8

  result = (unsigned int)a2 ^ a3;
  if ( a2 )
  {
    v5 = a2 >> 5;
    v6 = ~(a2 >> 5);
    v7 = a1 - 1;
    do
    {
      result = (32 * (_DWORD)result + ((unsigned int)result >> 2) + *(unsigned __int8 *)(v7 + a2))
             ^ (unsigned int)result;
      a2 += v6;
    }
    while ( a2 > v5 );
  }
  return result;
}
