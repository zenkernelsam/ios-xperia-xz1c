// _luaE_freeCI @ 0x100433800
__int64 __fastcall luaE_freeCI(__int64 result)
{
  __int64 v1; // x8
  __int64 v2; // x1
  __int64 v3; // x19
  __int64 v4; // x20

  v1 = *(_QWORD *)(result + 32);
  v2 = *(_QWORD *)(v1 + 24);
  *(_QWORD *)(v1 + 24) = 0;
  if ( v2 )
  {
    v3 = result;
    do
    {
      v4 = *(_QWORD *)(v2 + 24);
      result = luaM_realloc_(v3, v2, 72, 0);
      v2 = v4;
    }
    while ( v4 );
  }
  return result;
}
