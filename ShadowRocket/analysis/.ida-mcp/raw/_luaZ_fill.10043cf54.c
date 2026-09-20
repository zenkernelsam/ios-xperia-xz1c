// _luaZ_fill @ 0x10043cf54
__int64 __fastcall luaZ_fill(__int64 a1)
{
  unsigned __int8 *v2; // x0
  bool v3; // zf
  __int64 v5; // [xsp+8h] [xbp-18h] BYREF

  v2 = (unsigned __int8 *)(*(__int64 (__fastcall **)(_QWORD, _QWORD, __int64 *))(a1 + 16))(
                            *(_QWORD *)(a1 + 32),
                            *(_QWORD *)(a1 + 24),
                            &v5);
  if ( v2 )
    v3 = v5 == 0;
  else
    v3 = 1;
  if ( v3 )
    return 0xFFFFFFFFLL;
  *(_QWORD *)a1 = v5 - 1;
  *(_QWORD *)(a1 + 8) = v2 + 1;
  return *v2;
}
