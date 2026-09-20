// _luaT_callbinTM @ 0x100439474
__int64 __fastcall luaT_callbinTM(_QWORD *a1, _DWORD *a2, _DWORD *a3, _OWORD *a4, unsigned int a5)
{
  __int64 *v10; // x0
  __int64 v11; // x23

  v10 = luaT_gettmbyobj((__int64)a1, a2, a5);
  if ( !*((_DWORD *)v10 + 2) )
  {
    v10 = luaT_gettmbyobj((__int64)a1, a3, a5);
    if ( !*((_DWORD *)v10 + 2) )
      return 0;
  }
  v11 = 1;
  luaT_callTM(a1, v10, a2, a3, a4, 1);
  return v11;
}
