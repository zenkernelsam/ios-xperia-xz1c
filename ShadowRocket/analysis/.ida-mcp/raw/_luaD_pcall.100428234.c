// _luaD_pcall @ 0x100428234
__int64 __fastcall luaD_pcall(__int64 a1, void (__fastcall *a2)(__int64, __int64), __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v7; // x23
  char v8; // w24
  __int16 v9; // w25
  __int64 v10; // x22
  __int64 v11; // x21

  v7 = *(_QWORD *)(a1 + 32);
  v8 = *(_BYTE *)(a1 + 201);
  v9 = *(_WORD *)(a1 + 196);
  v10 = *(_QWORD *)(a1 + 176);
  *(_QWORD *)(a1 + 176) = a5;
  v11 = luaD_rawrunprotected(a1, a2, a3);
  if ( (_DWORD)v11 )
  {
    luaF_close(a1, *(_QWORD *)(a1 + 56) + a4);
    sub_10042751C(a1);
    *(_QWORD *)(a1 + 32) = v7;
    *(_BYTE *)(a1 + 201) = v8;
    *(_WORD *)(a1 + 196) = v9;
    luaD_shrinkstack(a1);
  }
  *(_QWORD *)(a1 + 176) = v10;
  return v11;
}
