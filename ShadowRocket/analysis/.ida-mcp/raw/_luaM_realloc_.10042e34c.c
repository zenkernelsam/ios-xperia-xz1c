// _luaM_realloc_ @ 0x10042e34c
__int64 __fastcall luaM_realloc_(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x23
  __int64 result; // x0
  __int64 v10; // x8
  __int64 v11; // x0

  v8 = *(_QWORD *)(a1 + 24);
  result = (*(__int64 (__fastcall **)(_QWORD))v8)(*(_QWORD *)(v8 + 8));
  if ( !a4
    || result
    || *(_QWORD *)(v8 + 232)
    && (luaC_fullgc(a1, 1),
        (result = (*(__int64 (__fastcall **)(_QWORD, __int64, __int64, __int64))v8)(*(_QWORD *)(v8 + 8), a2, a3, a4)) != 0) )
  {
    if ( a2 )
      v10 = a3;
    else
      v10 = 0;
    *(_QWORD *)(v8 + 24) += a4 - v10;
  }
  else
  {
    v11 = luaD_throw(a1, 4);
    return luaM_toobig(v11);
  }
  return result;
}
