// _luaD_throw @ 0x100427484
__int64 __fastcall luaD_throw(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  __int64 v4; // x20
  __int64 v5; // x8
  __int64 v6; // x8
  unsigned __int64 v7; // x9
  _OWORD *v8; // x9
  __int64 v9; // x0

  v2 = *(_QWORD *)(a1 + 88);
  if ( v2 )
  {
    *(_DWORD *)(v2 + 200) = a2;
    _longjmp((int *)(v2 + 8), 1);
  }
  v4 = *(_QWORD *)(a1 + 24);
  *(_BYTE *)(a1 + 10) = a2;
  v5 = *(_QWORD *)(v4 + 224);
  if ( !*(_QWORD *)(v5 + 88) )
  {
    if ( *(_QWORD *)(v4 + 216) )
    {
      sub_10042751C(a1);
      v6 = *(_QWORD *)(a1 + 32);
      v7 = *(_QWORD *)(a1 + 16);
      if ( *(_QWORD *)(v6 + 8) < v7 )
        *(_QWORD *)(v6 + 8) = v7;
      (*(void (__fastcall **)(__int64))(v4 + 216))(a1);
    }
    abort();
  }
  v8 = *(_OWORD **)(v5 + 16);
  *(_QWORD *)(v5 + 16) = v8 + 1;
  *v8 = *(_OWORD *)(*(_QWORD *)(a1 + 16) - 16LL);
  v9 = luaD_throw(*(_QWORD *)(v4 + 224), a2);
  return sub_10042751C(v9);
}
