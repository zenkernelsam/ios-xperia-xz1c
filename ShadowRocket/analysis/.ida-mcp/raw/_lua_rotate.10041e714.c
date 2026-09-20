// _lua_rotate @ 0x10041e714
__int128 *__fastcall lua_rotate(__int64 a1, __int64 a2, int a3)
{
  __int64 v4; // x20
  unsigned __int64 v5; // x21
  __int128 *result; // x0
  unsigned __int64 v7; // x8
  unsigned __int64 v8; // x9
  __int128 *v9; // x10
  __int128 v10; // q0
  bool v11; // cf
  __int128 *v12; // x8
  unsigned __int64 v13; // x9
  unsigned __int64 v14; // x8
  __int128 v15; // q0
  __int128 v16; // [xsp+0h] [xbp-40h]

  v4 = *(_QWORD *)(a1 + 16);
  v5 = v4 - 16;
  result = (__int128 *)sub_10041E7F8();
  v7 = v4 - 16 - 16LL * (unsigned int)a3;
  if ( a3 < 0 )
    v7 = (unsigned __int64)&result[-a3 - 1];
  if ( (unsigned __int64)result < v7 )
  {
    v8 = v7 - 16;
    v9 = result;
    do
    {
      v10 = *v9;
      *v9++ = *(_OWORD *)(v8 + 16);
      *(_OWORD *)(v8 + 16) = v10;
      v11 = (unsigned __int64)v9 >= v8;
      v8 -= 16LL;
    }
    while ( !v11 );
  }
  v12 = (__int128 *)(v7 + 16);
  if ( (unsigned __int64)v12 < v5 )
  {
    v13 = v4 - 32;
    do
    {
      v16 = *v12;
      *v12++ = *(_OWORD *)(v13 + 16);
      *(_OWORD *)(v13 + 16) = v16;
      v11 = (unsigned __int64)v12 >= v13;
      v13 -= 16LL;
    }
    while ( !v11 );
  }
  if ( (unsigned __int64)result < v5 )
  {
    v14 = v4 - 32;
    do
    {
      v15 = *result;
      *result++ = *(_OWORD *)(v14 + 16);
      *(_OWORD *)(v14 + 16) = v15;
      v11 = (unsigned __int64)result >= v14;
      v14 -= 16LL;
    }
    while ( !v11 );
  }
  return result;
}
