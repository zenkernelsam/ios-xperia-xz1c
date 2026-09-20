// _luaF_close @ 0x100428f40
__int64 __fastcall luaF_close(__int64 result, unsigned __int64 a2)
{
  __int64 v3; // x1
  __int64 v4; // x20
  _OWORD *v5; // x8
  _OWORD *v6; // x9

  v3 = *(_QWORD *)(result + 64);
  if ( v3 )
  {
    v4 = result;
    do
    {
      v5 = *(_OWORD **)v3;
      if ( *(_QWORD *)v3 < a2 )
        break;
      v6 = (_OWORD *)(v3 + 16);
      *(_QWORD *)(v4 + 64) = *(_QWORD *)(v3 + 16);
      if ( *(_QWORD *)(v3 + 8) )
      {
        *v6 = *v5;
        *(_QWORD *)v3 = v6;
        if ( (*(_BYTE *)(v3 + 24) & 0x40) != 0 )
          result = luaC_upvalbarrier_(v4);
      }
      else
      {
        result = luaM_realloc_(v4, v3, 32, 0);
      }
      v3 = *(_QWORD *)(v4 + 64);
    }
    while ( v3 );
  }
  return result;
}
