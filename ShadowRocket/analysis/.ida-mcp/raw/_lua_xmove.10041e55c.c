// _lua_xmove @ 0x10041e55c
__n128 __fastcall lua_xmove(__int64 a1, __int64 a2, int a3)
{
  __int64 v3; // x8
  __n128 *v4; // x9
  __n128 result; // q0

  if ( a1 != a2 )
  {
    *(_QWORD *)(a1 + 16) -= 16LL * a3;
    if ( a3 >= 1 )
    {
      v3 = 0;
      v4 = *(__n128 **)(a2 + 16);
      do
      {
        result = *(__n128 *)(*(_QWORD *)(a1 + 16) + v3);
        *v4 = result;
        v4 = (__n128 *)(*(_QWORD *)(a2 + 16) + 16LL);
        *(_QWORD *)(a2 + 16) = v4;
        v3 += 16;
      }
      while ( 16LL * (unsigned int)a3 != v3 );
    }
  }
  return result;
}
