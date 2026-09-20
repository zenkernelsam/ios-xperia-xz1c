// _lua_checkstack @ 0x10041e4a8
__int64 __fastcall lua_checkstack(_QWORD *a1, int a2)
{
  __int64 v2; // x20
  __int64 v3; // x8
  __int64 v4; // x9
  unsigned __int64 v5; // x8
  int v8; // [xsp+Ch] [xbp-14h] BYREF

  v8 = a2;
  v2 = a1[4];
  v3 = a1[2];
  v4 = a2;
  if ( a2 >= (a1[6] - v3) >> 4 )
  {
    if ( (int)(((unsigned __int64)(v3 - a1[7]) >> 4) + 5) > 1000000 - a2
      || (unsigned int)luaD_rawrunprotected(a1, sub_10041E554, &v8) )
    {
      return 0;
    }
    v3 = a1[2];
    v4 = v8;
  }
  v5 = v3 + 16 * v4;
  if ( *(_QWORD *)(v2 + 8) < v5 )
    *(_QWORD *)(v2 + 8) = v5;
  return 1;
}
