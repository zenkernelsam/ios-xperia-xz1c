// _lua_concat @ 0x10041ff20
__int64 __fastcall lua_concat(__int64 result, __int64 a2)
{
  __int64 v3; // x19
  __int64 v4; // x20

  v3 = result;
  if ( (int)a2 < 2 )
  {
    if ( !(_DWORD)a2 )
    {
      v4 = *(_QWORD *)(result + 16);
      result = luaS_newlstr(result, "", 0);
      *(_QWORD *)v4 = result;
      *(_DWORD *)(v4 + 8) = *(unsigned __int8 *)(result + 8) | 0x40;
      *(_QWORD *)(v3 + 16) += 16LL;
    }
  }
  else
  {
    if ( *(__int64 *)(*(_QWORD *)(result + 24) + 24LL) >= 1 )
      luaC_step(result);
    return luaV_concat(v3, a2);
  }
  return result;
}
