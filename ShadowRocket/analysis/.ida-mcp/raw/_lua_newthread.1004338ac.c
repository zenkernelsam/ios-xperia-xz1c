// _lua_newthread @ 0x1004338ac
__int64 __fastcall lua_newthread(__int64 a1)
{
  __int64 v2; // x21
  __int64 v3; // x0
  __int64 v4; // x20
  __int64 v5; // x8

  v2 = *(_QWORD *)(a1 + 24);
  if ( *(__int64 *)(v2 + 24) >= 1 )
    luaC_step(a1);
  v3 = luaM_realloc_(a1, 0, 8, 216);
  *(_BYTE *)(v3 + 17) = *(_BYTE *)(v2 + 84) & 3;
  *(_BYTE *)(v3 + 16) = 8;
  *(_QWORD *)(v3 + 8) = *(_QWORD *)(v2 + 88);
  v4 = v3 + 8;
  *(_QWORD *)(v2 + 88) = v3 + 8;
  v5 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v5 = v3 + 8;
  *(_DWORD *)(v5 + 8) = 72;
  *(_QWORD *)(a1 + 16) += 16LL;
  *(_QWORD *)(v3 + 32) = v2;
  *(_QWORD *)(v3 + 40) = 0;
  *(_QWORD *)(v3 + 184) = 0;
  *(_QWORD *)(v3 + 192) = 0;
  *(_QWORD *)(v3 + 88) = v3 + 8;
  *(_QWORD *)(v3 + 96) = 0;
  *(_QWORD *)(v3 + 176) = 0;
  *(_WORD *)(v3 + 208) = 256;
  *(_QWORD *)(v3 + 64) = 0;
  *(_QWORD *)(v3 + 72) = 0;
  *(_DWORD *)(v3 + 204) = 1;
  *(_BYTE *)(v3 + 18) = 0;
  *(_BYTE *)(v3 + 208) = *(_BYTE *)(a1 + 200);
  LODWORD(v5) = *(_DWORD *)(a1 + 188);
  *(_QWORD *)(v3 + 176) = *(_QWORD *)(a1 + 168);
  *(_DWORD *)(v3 + 196) = v5;
  *(_DWORD *)(v3 + 200) = v5;
  *(_QWORD *)v3 = *(_QWORD *)(*(_QWORD *)(v2 + 224) - 8LL);
  sub_100433998(v3 + 8, a1);
  return v4;
}
