// _luaS_resize @ 0x100433e78
__int64 __fastcall luaS_resize(__int64 result, int a2)
{
  __int64 v3; // x20
  __int64 v4; // x21
  int v5; // w9
  int v6; // w8
  __int64 v7; // x10
  __int64 i; // x9
  __int64 v9; // x12
  __int64 v10; // x11
  unsigned int v11; // w8
  __int64 v12; // x13

  v3 = result;
  v4 = *(_QWORD *)(result + 24);
  v5 = *(_DWORD *)(v4 + 60);
  v6 = v5;
  if ( v5 < a2 )
  {
    result = luaM_realloc_(result, *(_QWORD *)(v4 + 48), 8LL * v5, 8LL * a2);
    *(_QWORD *)(v4 + 48) = result;
    v6 = *(_DWORD *)(v4 + 60);
    if ( v6 < a2 )
    {
      v7 = v6;
      do
        *(_QWORD *)(*(_QWORD *)(v4 + 48) + 8 * v7++) = 0;
      while ( a2 != v7 );
    }
  }
  if ( v6 >= 1 )
  {
    for ( i = 0; i < v6; ++i )
    {
      v9 = *(_QWORD *)(v4 + 48);
      v10 = *(_QWORD *)(v9 + 8 * i);
      *(_QWORD *)(v9 + 8 * i) = 0;
      if ( v10 )
      {
        do
        {
          v11 = *(_DWORD *)(v10 + 12) & (a2 - 1);
          v12 = *(_QWORD *)(v10 + 16);
          *(_QWORD *)(v10 + 16) = *(_QWORD *)(*(_QWORD *)(v4 + 48) + 8LL * v11);
          *(_QWORD *)(*(_QWORD *)(v4 + 48) + 8LL * v11) = v10;
          v10 = v12;
        }
        while ( v12 );
        v6 = *(_DWORD *)(v4 + 60);
      }
    }
  }
  if ( v6 > a2 )
  {
    result = luaM_realloc_(v3, *(_QWORD *)(v4 + 48), 8LL * v6, 8LL * a2);
    *(_QWORD *)(v4 + 48) = result;
  }
  *(_DWORD *)(v4 + 60) = a2;
  return result;
}
