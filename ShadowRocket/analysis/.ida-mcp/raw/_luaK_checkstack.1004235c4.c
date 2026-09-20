// _luaK_checkstack @ 0x1004235c4
__int64 __fastcall luaK_checkstack(__int64 result, int a2)
{
  int v2; // w8
  __int64 v3; // x0

  v2 = *(unsigned __int8 *)(result + 60) + a2;
  if ( v2 > *(unsigned __int8 *)(*(_QWORD *)result + 12LL) )
  {
    if ( (unsigned int)v2 >= 0xFF )
    {
      v3 = luaX_syntaxerror(*(_QWORD *)(result + 16), "function or expression needs too many registers");
      return luaK_reserveregs(v3);
    }
    else
    {
      *(_BYTE *)(*(_QWORD *)result + 12LL) = v2;
    }
  }
  return result;
}
