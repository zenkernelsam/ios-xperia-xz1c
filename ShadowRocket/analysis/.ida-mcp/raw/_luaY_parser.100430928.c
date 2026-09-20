// _luaY_parser @ 0x100430928
__int64 __fastcall luaY_parser(__int64 a1, __int64 a2, __int64 a3, _DWORD *a4, char *a5, int a6)
{
  __int64 v12; // x20
  __int64 v13; // x8
  __int64 v14; // x8
  __int64 v15; // x8
  __int64 v16; // x8
  __int64 v17; // x0
  __int64 v18; // x26
  __int64 v19; // x0
  _DWORD *v20; // x9
  int v21; // w8
  int v22; // w8
  __n128 v23; // q0
  __int64 v25; // x0
  __int64 v26; // x1
  __int64 v27; // x2
  _QWORD v28[4]; // [xsp+8h] [xbp-138h] BYREF
  __int128 v29; // [xsp+28h] [xbp-118h]
  int v30; // [xsp+38h] [xbp-108h]
  int v31; // [xsp+3Ch] [xbp-104h]
  int v32; // [xsp+40h] [xbp-100h]
  char v33; // [xsp+44h] [xbp-FCh]
  _DWORD v34[12]; // [xsp+48h] [xbp-F8h] BYREF
  _QWORD *v35; // [xsp+78h] [xbp-C8h]
  __int64 v36; // [xsp+90h] [xbp-B0h]
  __int64 v37; // [xsp+98h] [xbp-A8h]
  _DWORD *v38; // [xsp+A0h] [xbp-A0h]
  __int64 v39; // [xsp+A8h] [xbp-98h]
  __int64 v40; // [xsp+B0h] [xbp-90h]
  _DWORD v41[4]; // [xsp+C0h] [xbp-80h] BYREF
  __int64 v42; // [xsp+D0h] [xbp-70h]
  __int64 v43; // [xsp+D8h] [xbp-68h] BYREF
  int v44; // [xsp+E0h] [xbp-60h]
  int v45; // [xsp+E4h] [xbp-5Ch]
  char v46; // [xsp+E8h] [xbp-58h]
  char v47; // [xsp+E9h] [xbp-57h]
  char v48; // [xsp+EAh] [xbp-56h]

  v12 = luaF_newLclosure(a1, 1u);
  v13 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v13 = v12;
  *(_DWORD *)(v13 + 8) = 70;
  v14 = *(_QWORD *)(a1 + 16) + 16LL;
  *(_QWORD *)(a1 + 16) = v14;
  if ( *(_QWORD *)(a1 + 48) - v14 <= 15 )
    luaD_growstack(a1, 0);
  v37 = luaH_new(a1);
  v15 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v15 = v37;
  *(_DWORD *)(v15 + 8) = 69;
  v16 = *(_QWORD *)(a1 + 16) + 16LL;
  *(_QWORD *)(a1 + 16) = v16;
  if ( *(_QWORD *)(a1 + 48) - v16 <= 15 )
    luaD_growstack(a1, 0);
  luaF_newproto(a1);
  v18 = v17;
  *(_QWORD *)(v12 + 24) = v17;
  v28[0] = v17;
  v19 = luaS_new(a1, a5);
  *(_QWORD *)(v18 + 104) = v19;
  v36 = a3;
  v38 = a4;
  a4[10] = 0;
  a4[6] = 0;
  a4[2] = 0;
  luaX_setinput(a1, (__int64)v34, a2, v19, a6);
  v20 = v38;
  v28[1] = v35;
  v28[2] = v34;
  v35 = v28;
  v29 = xmmword_100664860;
  v32 = 0;
  v33 = 0;
  v21 = v38[2];
  v30 = 0;
  v31 = v21;
  *(_QWORD *)(v18 + 104) = v39;
  v48 = 0;
  v46 = 0;
  v22 = v20[10];
  *(_WORD *)(v18 + 11) = 513;
  LODWORD(v20) = v20[6];
  v44 = v22;
  v45 = (int)v20;
  v47 = 0;
  v43 = 0;
  v28[3] = &v43;
  v42 = -1;
  v41[0] = 8;
  v41[2] = 0;
  sub_100430B20(v28, v40, v41);
  v23 = luaX_next(v34);
  sub_100430C7C(v34, v23);
  if ( v34[4] == 289 )
  {
    sub_100430CF0(v34);
    *(_QWORD *)(a1 + 16) -= 16LL;
    return v12;
  }
  else
  {
    v25 = sub_100433374(v34, 289);
    return sub_100430B20(v25, v26, v27);
  }
}
