// _luaD_protectedparser @ 0x1004282c8
__int64 __fastcall luaD_protectedparser(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v5; // x20
  __int64 v7; // [xsp+0h] [xbp-70h] BYREF
  __int64 v8; // [xsp+8h] [xbp-68h]
  __int64 v9; // [xsp+18h] [xbp-58h]
  __int64 v10; // [xsp+20h] [xbp-50h]
  int v11; // [xsp+2Ch] [xbp-44h]
  __int64 v12; // [xsp+30h] [xbp-40h]
  int v13; // [xsp+3Ch] [xbp-34h]
  __int64 v14; // [xsp+40h] [xbp-30h]
  int v15; // [xsp+4Ch] [xbp-24h]
  __int64 v16; // [xsp+50h] [xbp-20h]
  __int64 v17; // [xsp+58h] [xbp-18h]

  ++*(_WORD *)(a1 + 196);
  v16 = a4;
  v17 = a3;
  v11 = 0;
  v12 = 0;
  v13 = 0;
  v14 = 0;
  v15 = 0;
  v7 = a2;
  v8 = 0;
  v9 = 0;
  v10 = 0;
  v5 = luaD_pcall(
         a1,
         (void (__fastcall *)(__int64, __int64))sub_1004283B8,
         (__int64)&v7,
         *(_QWORD *)(a1 + 16) - *(_QWORD *)(a1 + 56),
         *(_QWORD *)(a1 + 176));
  v8 = luaM_realloc_(a1, v8, v9, 0);
  v9 = 0;
  luaM_realloc_(a1, v10, 2LL * v11, 0);
  luaM_realloc_(a1, v12, 24LL * v13, 0);
  luaM_realloc_(a1, v14, 24LL * v15, 0);
  --*(_WORD *)(a1 + 196);
  return v5;
}
