// _wireguard_tick @ 0x1003ac368
__int64 __fastcall wireguard_tick(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned __int64 v6; // x23
  uint64_t v7; // x0
  uint64_t v8; // x21
  __int64 v9; // x8
  __int64 v10; // x8
  int v11; // w9
  bool v12; // zf
  __int64 v13; // x8
  unsigned __int64 v14; // x8
  __int64 v15; // x10
  __int64 v16; // x10
  int v17; // w11
  bool v18; // zf
  __int64 v19; // x10
  __int64 v20; // x8
  __int64 v21; // x8
  _BOOL4 v22; // w8
  _BOOL4 v23; // w9
  unsigned int v24; // w9
  unsigned __int64 v25; // x8
  __int64 v26; // x9
  _BOOL4 v27; // w21
  unsigned int v28; // w8
  int v29; // w0
  uint64_t v30; // x0
  __int64 v32; // x8
  int v33; // w0
  _QWORD v34[2]; // [xsp+0h] [xbp-40h] BYREF

  v6 = 540000;
  v34[0] = 0;
  v34[1] = 0;
  v7 = wireguard_sys_now();
  v8 = v7;
  v9 = *(_QWORD *)(a1 + 296);
  if ( *(_BYTE *)(v9 + 212) == 1 )
  {
    v11 = *(_DWORD *)(v9 + 252);
    v10 = *(unsigned int *)(v9 + 256);
    v12 = !v10 && v11 == 0;
    v13 = 3000 * v10;
    if ( !v12 )
      v6 = v13;
  }
  if ( *(_BYTE *)(a1 + 408) == 1 )
  {
    if ( v7 - *(_QWORD *)(a1 + 416) < v6 )
      goto LABEL_10;
    keypair_destroy(a1 + 696);
    keypair_destroy(a1 + 408);
    keypair_destroy(a1 + 552);
    *(_OWORD *)(a1 + 976) = 0u;
    *(_OWORD *)(a1 + 948) = 0u;
    *(_OWORD *)(a1 + 964) = 0u;
    *(_OWORD *)(a1 + 916) = 0u;
    *(_OWORD *)(a1 + 932) = 0u;
    *(_OWORD *)(a1 + 884) = 0u;
    *(_OWORD *)(a1 + 900) = 0u;
    *(_OWORD *)(a1 + 852) = 0u;
    *(_OWORD *)(a1 + 868) = 0u;
    if ( (*(_BYTE *)(a1 + 408) & 1) != 0 )
    {
LABEL_10:
      v14 = 180000;
      v15 = *(_QWORD *)(a1 + 296);
      if ( *(_BYTE *)(v15 + 212) == 1 )
      {
        v17 = *(_DWORD *)(v15 + 252);
        v16 = *(unsigned int *)(v15 + 256);
        v18 = !v16 && v17 == 0;
        v19 = 1000 * v16;
        if ( !v18 )
          v14 = v19;
      }
      if ( v8 - *(_QWORD *)(a1 + 416) >= v14 || *(_QWORD *)(a1 + 464) >= 0xFFFFFFFFFFFFDFFFLL )
        keypair_destroy(a1 + 408);
    }
  }
  if ( !*(_WORD *)(a1 + 304)
    || (*(_BYTE *)(a1 + 408) & 1) == 0 && *(_BYTE *)(a1 + 552) != 1
    || v8 - *(_QWORD *)(a1 + 1120) < 1000 * (unsigned __int64)*(unsigned __int16 *)(a1 + 304) )
  {
    v20 = *(_QWORD *)(a1 + 296);
    if ( *(_BYTE *)(v20 + 212) != 1 )
      goto LABEL_35;
    if ( *(_BYTE *)(a1 + 1180) != 1
      || v8 - *(_QWORD *)(a1 + 1160) < 1000 * (unsigned __int64)*(unsigned int *)(a1 + 1176) )
    {
      goto LABEL_32;
    }
  }
  if ( *(_BYTE *)(a1 + 212) == 1
    && *(_BYTE *)(a1 + 1180) == 1
    && v8 - *(_QWORD *)(a1 + 1160) >= 1000 * (unsigned __int64)*(unsigned int *)(a1 + 1176) )
  {
    *(_BYTE *)(a1 + 1180) = 0;
    sub_1003ABB40(a1, 0, 0, a2, a3, v34);
    if ( *(_BYTE *)(a1 + 1181) == 1 )
    {
      *(_BYTE *)(a1 + 1181) = 0;
      *(_QWORD *)(a1 + 1160) = v8;
      v32 = *(_QWORD *)(a1 + 296);
      if ( *(_DWORD *)(v32 + 260) || *(_DWORD *)(v32 + 264) )
        v33 = sub_1003AC9CC(v32 + 260);
      else
        v33 = 10;
      *(_DWORD *)(a1 + 1176) = v33;
      *(_BYTE *)(a1 + 1180) = 1;
    }
  }
  else
  {
    sub_1003ABB40(a1, 0, 0, a2, a3, v34);
  }
  if ( LODWORD(v34[0]) != 2 )
    return v34[0];
  *(_BYTE *)(a1 + 1136) = 1;
  LODWORD(v34[0]) = 0;
  v20 = *(_QWORD *)(a1 + 296);
  if ( (*(_BYTE *)(v20 + 212) & 1) == 0 )
  {
LABEL_35:
    v21 = *(_QWORD *)(a1 + 1112);
    if ( v21 && (v8 - v21) >> 3 <= 0x270 )
      return v34[0];
    if ( *(_BYTE *)(a1 + 408) == 1 && (*(_BYTE *)(a1 + 409) & 1) == 0 )
    {
      v22 = 0;
      v23 = v8 - *(_QWORD *)(a1 + 416) > 0x2980F;
      goto LABEL_48;
    }
    goto LABEL_47;
  }
LABEL_32:
  if ( *(_BYTE *)(a1 + 1137) == 1 )
  {
    if ( *(_QWORD *)(a1 + 1152) > v8 )
      return v34[0];
  }
  else
  {
    v24 = *(_DWORD *)(v20 + 244);
    if ( v24 || *(_DWORD *)(v20 + 248) )
      v25 = 1000LL * v24;
    else
      v25 = 5000;
    v26 = *(_QWORD *)(a1 + 1112);
    if ( v26 && v8 - v26 < v25 )
      return v34[0];
  }
  if ( *(_BYTE *)(a1 + 1182) == 1 )
  {
    v23 = 0;
    v22 = *(_QWORD *)(a1 + 1168) <= v8;
    goto LABEL_48;
  }
LABEL_47:
  v22 = 0;
  v23 = 0;
LABEL_48:
  if ( (*(_BYTE *)(a1 + 1136) & 1) == 0
    && ((*(unsigned __int8 *)(a1 + 1137) | (v22 || v23)) & 1) == 0
    && ((*(_BYTE *)(a1 + 408) & 1) != 0 || *(_BYTE *)(a1 + 289) != 1) )
  {
    return v34[0];
  }
  if ( *(_BYTE *)(a1 + 212) == 1 )
  {
    v27 = *(_BYTE *)(a1 + 1182) == 1 && v8 >= *(_QWORD *)(a1 + 1168);
    if ( *(_BYTE *)(a1 + 1137) == 1 )
    {
      v28 = *(_DWORD *)(a1 + 1140);
      if ( v28 > *(_DWORD *)(a1 + 1144) )
      {
        *(_WORD *)(a1 + 1136) = 0;
        if ( (*(_BYTE *)(a1 + 408) & 1) == 0 )
          LODWORD(v34[0]) = 2;
        return v34[0];
      }
      *(_DWORD *)(a1 + 1140) = v28 + 1;
    }
    else
    {
      *(_BYTE *)(a1 + 1137) = 1;
      *(_DWORD *)(a1 + 1140) = 0;
      if ( *(_DWORD *)(a1 + 268) || *(_DWORD *)(a1 + 272) )
        v29 = sub_1003AC9CC(a1 + 268);
      else
        v29 = 18;
      *(_DWORD *)(a1 + 1144) = v29;
    }
  }
  else
  {
    v27 = 0;
  }
  if ( (wireguard_create_handshake_initiation(a1, a2) & 1) != 0 )
  {
    *(_BYTE *)(a1 + 1136) = 0;
    v30 = wireguard_sys_now();
    *(_QWORD *)(a1 + 1112) = v30;
    sub_1003AC7F8(a1 + 288, v30);
    if ( v27 )
      *(_BYTE *)(a1 + 1182) = 0;
    if ( *(_BYTE *)(*(_QWORD *)(a1 + 296) + 212LL) == 1 )
      *(_BYTE *)(a1 + 1180) = 0;
    *(_OWORD *)(a1 + 1017) = *(_OWORD *)(a2 + 116);
    *(_BYTE *)(a1 + 1016) = 1;
    LODWORD(v34[0]) = 1;
  }
  else
  {
    LODWORD(v34[0]) = 2;
  }
  return v34[0];
}
