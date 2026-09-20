// _lua_getupvalue @ 0x10042004c
__n128 __fastcall lua_getupvalue(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  __n128 result; // q0
  __n128 *v7; // [xsp+8h] [xbp-18h] BYREF

  v7 = 0;
  v5 = sub_10041E7F8(a1, a2);
  if ( sub_1004200B0(v5, a3, &v7, 0, 0) )
  {
    result = *v7;
    *(__n128 *)*(_QWORD *)(a1 + 16) = *v7;
    *(_QWORD *)(a1 + 16) += 16LL;
  }
  return result;
}
