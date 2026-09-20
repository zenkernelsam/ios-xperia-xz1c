// _lua_getstack @ 0x1004263d4
__int64 __fastcall lua_getstack(__int64 a1, int a2, __int64 a3)
{
  __int64 v3; // x10
  __int64 v4; // x8
  _BOOL4 v5; // w9
  __int64 result; // x0

  if ( a2 < 0 )
    return 0;
  v3 = a1 + 96;
  v4 = *(_QWORD *)(a1 + 32);
  v5 = v4 != a1 + 96;
  if ( a2 && v4 != a1 + 96 )
  {
    do
    {
      v4 = *(_QWORD *)(v4 + 16);
      v5 = v4 != v3;
      --a2;
    }
    while ( a2 && v4 != v3 );
  }
  result = 0;
  if ( !a2 && v5 )
  {
    *(_QWORD *)(a3 + 120) = v4;
    return 1;
  }
  return result;
}
