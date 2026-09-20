// _luaE_shrinkCI @ 0x100433848
__int64 __fastcall luaE_shrinkCI(__int64 result)
{
  __int64 v1; // x21
  __int64 v2; // x1
  _QWORD *v3; // x20
  __int64 v4; // x19
  __int64 v5; // x22

  v1 = *(_QWORD *)(result + 32);
  v3 = (_QWORD *)(v1 + 24);
  v2 = *(_QWORD *)(v1 + 24);
  if ( v2 )
  {
    v4 = result;
    do
    {
      v5 = *(_QWORD *)(v2 + 24);
      if ( !v5 )
        break;
      result = luaM_realloc_(v4, v2, 72, 0);
      *v3 = v5;
      v3 = (_QWORD *)(v5 + 24);
      v2 = *(_QWORD *)(v5 + 24);
      *(_QWORD *)(v5 + 16) = v1;
      v1 = v5;
    }
    while ( v2 );
  }
  return result;
}
