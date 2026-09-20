// _lua_newstate @ 0x100433aac
__int64 __fastcall lua_newstate(__int64 (__fastcall *a1)(__int64, _QWORD, __int64, __int64), __int64 a2)
{
  __int64 v4; // x0
  __int64 v5; // x19
  int v7; // [xsp+4h] [xbp-4Ch] BYREF
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF

  v4 = a1(a2, 0, 8, 1744);
  v5 = v4;
  if ( v4 )
  {
    *(_QWORD *)(v4 + 8) = 0;
    v5 = v4 + 8;
    *(_BYTE *)(v4 + 16) = 8;
    *(_BYTE *)(v4 + 300) = 1;
    *(_WORD *)(v4 + 17) = 1;
    *(_QWORD *)(v4 + 216) = a1;
    *(_QWORD *)(v4 + 32) = v4 + 216;
    *(_QWORD *)(v4 + 40) = 0;
    *(_DWORD *)(v4 + 192) = 0;
    *(_QWORD *)(v4 + 88) = v4 + 8;
    *(_QWORD *)(v4 + 96) = 0;
    *(_OWORD *)(v4 + 176) = 0u;
    *(_WORD *)(v4 + 208) = 256;
    *(_QWORD *)(v4 + 196) = 0;
    *(_OWORD *)(v4 + 64) = 0u;
    *(_DWORD *)(v4 + 204) = 1;
    *(_QWORD *)(v4 + 224) = a2;
    *(_QWORD *)(v4 + 440) = v4 + 8;
    v7 = time(0);
    v8[0] = v5;
    v8[1] = &v7;
    v8[2] = &luaO_nilobject_;
    v8[3] = lua_newstate;
    *(_DWORD *)(v5 + 288) = luaS_hash(v8, 32);
    *(_BYTE *)(v5 + 295) = 0;
    *(_DWORD *)(v5 + 280) = 0;
    *(_QWORD *)(v5 + 400) = 0;
    *(_QWORD *)(v5 + 424) = 0;
    *(_QWORD *)(v5 + 440) = 0;
    *(_QWORD *)(v5 + 248) = 0;
    *(_OWORD *)(v5 + 256) = 0u;
    *(_WORD *)(v5 + 293) = 7;
    *(_OWORD *)(v5 + 296) = 0u;
    *(_OWORD *)(v5 + 312) = 0u;
    *(_OWORD *)(v5 + 328) = 0u;
    *(_OWORD *)(v5 + 344) = 0u;
    *(_OWORD *)(v5 + 360) = 0u;
    *(_OWORD *)(v5 + 376) = 0u;
    *(_OWORD *)(v5 + 224) = xmmword_1006648A0;
    *(_QWORD *)(v5 + 408) = 0xC800000000LL;
    *(_DWORD *)(v5 + 416) = 200;
    *(_QWORD *)(v5 + 712) = 0;
    *(_OWORD *)(v5 + 696) = 0u;
    *(_OWORD *)(v5 + 680) = 0u;
    *(_OWORD *)(v5 + 664) = 0u;
    *(_OWORD *)(v5 + 648) = 0u;
    if ( (unsigned int)luaD_rawrunprotected(v5, (void (__fastcall *)(__int64, __int64))sub_100433C84, 0) )
    {
      sub_100433D60(v5);
      return 0;
    }
  }
  return v5;
}
