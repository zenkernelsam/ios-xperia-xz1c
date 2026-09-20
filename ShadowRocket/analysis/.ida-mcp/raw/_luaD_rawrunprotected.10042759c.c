// _luaD_rawrunprotected @ 0x10042759c
__int64 __fastcall luaD_rawrunprotected(__int64 a1, void (__fastcall *a2)(__int64, __int64), __int64 a3)
{
  __int16 v6; // w22
  __int64 v8; // [xsp+0h] [xbp-100h] BYREF
  int v9[48]; // [xsp+8h] [xbp-F8h] BYREF
  unsigned int v10; // [xsp+C8h] [xbp-38h]

  v6 = *(_WORD *)(a1 + 198);
  v10 = 0;
  v8 = *(_QWORD *)(a1 + 88);
  *(_QWORD *)(a1 + 88) = &v8;
  if ( !_setjmp(v9) )
    a2(a1, a3);
  *(_QWORD *)(a1 + 88) = v8;
  *(_WORD *)(a1 + 198) = v6;
  return v10;
}
