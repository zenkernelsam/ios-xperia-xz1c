// _wireguard_next_tick_time_ns @ 0x1003abf40
unsigned __int64 __fastcall wireguard_next_tick_time_ns(__int64 a1)
{
  uint64_t v2; // x0
  uint64_t v3; // x8
  unsigned __int64 v4; // x10
  int v5; // w9
  unsigned __int64 v6; // x12
  __int64 v7; // x13
  unsigned __int64 v9; // x15
  bool v10; // cc
  unsigned __int64 v11; // x12
  unsigned __int64 v12; // x12
  unsigned __int64 result; // x0
  unsigned __int64 v14; // x13
  unsigned __int64 v15; // x13
  unsigned __int64 v16; // x14
  __int64 v17; // x15
  unsigned __int64 v18; // x14
  unsigned __int64 v19; // x14
  unsigned __int64 v20; // x14
  unsigned __int64 v21; // x13
  unsigned int v22; // w16
  unsigned __int64 v23; // x15
  unsigned __int64 v24; // x14
  bool v25; // cf
  unsigned int v26; // w15
  unsigned __int64 v27; // x14
  unsigned __int64 v28; // x15
  unsigned __int64 v29; // x14
  unsigned __int64 v30; // x14
  unsigned __int64 v31; // x13
  __int64 v32; // x15
  unsigned __int64 v33; // x17
  unsigned __int64 v34; // x1
  unsigned __int64 v35; // x17
  unsigned __int64 v36; // x8
  unsigned __int64 v37; // x17
  __int64 v38; // x13
  int v39; // w14
  bool v40; // zf
  __int64 v41; // x13
  unsigned __int64 v42; // x13
  __int64 v43; // x8
  __int64 v44; // x11
  unsigned __int64 v45; // x11
  unsigned __int64 v46; // x10
  __int64 v47; // x15
  int v48; // w16
  bool v49; // zf
  __int64 v50; // x15

  if ( !a1 )
    return -1;
  v2 = wireguard_sys_now_ns();
  v3 = v2;
  v4 = v2 / 0xF4240;
  v5 = *(unsigned __int8 *)(a1 + 408);
  if ( v5 != 1 )
  {
    v12 = -1;
    goto LABEL_16;
  }
  if ( *(_QWORD *)(a1 + 464) > 0xFFFFFFFFFFFFDFFELL )
    return 0;
  v6 = 180000;
  v7 = *(_QWORD *)(a1 + 296);
  if ( *(_BYTE *)(v7 + 212) == 1 && (*(_DWORD *)(v7 + 256) || *(_DWORD *)(v7 + 252) != 0) )
    v6 = 1000LL * *(unsigned int *)(v7 + 256);
  v9 = v4 - *(_QWORD *)(a1 + 416);
  v10 = v6 > v9;
  v11 = v6 - v9;
  if ( !v10 )
    return 0;
  if ( v11 <= ~v2 / 0xF4240 )
  {
    v12 = 1000000 * v4 + 1000000 * v11;
    if ( !v12 )
      return 0;
  }
  else
  {
    v12 = -1;
  }
  v37 = 540000;
  if ( *(_BYTE *)(v7 + 212) )
  {
    v39 = *(_DWORD *)(v7 + 252);
    v38 = *(unsigned int *)(v7 + 256);
    v40 = !v38 && v39 == 0;
    v41 = 3000 * v38;
    if ( !v40 )
      v37 = v41;
  }
  v42 = v37 - v9;
  if ( v37 > v9 )
  {
    if ( v42 <= ~v2 / 0xF4240 )
    {
      v14 = 1000000 * v42 + 1000000 * v4;
      goto LABEL_17;
    }
LABEL_16:
    v14 = -1;
    goto LABEL_17;
  }
  v14 = 0;
LABEL_17:
  if ( v14 >= v12 )
    result = v12;
  else
    result = v14;
  if ( (*(_BYTE *)(a1 + 1136) & 1) != 0 || (*(_BYTE *)(a1 + 1137) & 1) != 0 )
    goto LABEL_22;
  if ( (v5 & 1) != 0 )
  {
    if ( (*(_BYTE *)(*(_QWORD *)(a1 + 296) + 212LL) & 1) == 0 )
    {
      if ( (*(_BYTE *)(a1 + 409) & 1) == 0 )
      {
        v20 = v4 - *(_QWORD *)(a1 + 416);
        if ( v20 < 0x29810 )
        {
          v21 = 170000 - v20;
          goto LABEL_58;
        }
LABEL_22:
        v15 = 0;
LABEL_23:
        v16 = *(_QWORD *)(a1 + 1112);
        if ( !v16 )
          goto LABEL_42;
        v17 = *(_QWORD *)(a1 + 296);
        if ( *(_BYTE *)(v17 + 212) != 1 )
          goto LABEL_36;
        if ( *(_BYTE *)(a1 + 1137) == 1 )
        {
          v18 = *(_QWORD *)(a1 + 1152);
          v10 = v18 > v4;
          v19 = v18 - v4;
          if ( !v10 )
          {
LABEL_27:
            v16 = 0;
            goto LABEL_42;
          }
LABEL_39:
          if ( v19 <= ~v3 / 0xF4240 )
            v16 = 1000000 * v19 + 1000000 * v4;
          else
            v16 = -1;
LABEL_42:
          if ( v16 > v15 )
            v15 = v16;
          goto LABEL_44;
        }
        v22 = *(_DWORD *)(v17 + 244);
        if ( v22 || *(_DWORD *)(v17 + 248) )
          v23 = 1000LL * v22;
        else
LABEL_36:
          v23 = 5000;
        v24 = v4 - v16;
        v25 = v23 >= v24;
        v19 = v23 - v24;
        if ( v19 == 0 || !v25 )
          goto LABEL_27;
        goto LABEL_39;
      }
LABEL_59:
      v15 = -1;
      goto LABEL_44;
    }
  }
  else
  {
    if ( (*(_BYTE *)(a1 + 289) & 1) != 0 )
      goto LABEL_22;
    if ( *(_BYTE *)(*(_QWORD *)(a1 + 296) + 212LL) != 1 )
    {
      v26 = *(unsigned __int16 *)(a1 + 304);
      v15 = -1;
      v30 = -1;
      if ( !*(_WORD *)(a1 + 304) )
        goto LABEL_61;
      goto LABEL_48;
    }
  }
  if ( *(_BYTE *)(a1 + 1182) != 1 )
    goto LABEL_59;
  v31 = *(_QWORD *)(a1 + 1168);
  v10 = v31 > v4;
  v21 = v31 - v4;
  if ( !v10 )
    goto LABEL_22;
LABEL_58:
  if ( v21 > ~v3 / 0xF4240 )
    goto LABEL_59;
  v15 = 1000000 * v4 + 1000000 * v21;
  if ( v15 != -1 )
    goto LABEL_23;
LABEL_44:
  if ( result >= v15 )
    result = v15;
  v26 = *(unsigned __int16 *)(a1 + 304);
  if ( !*(_WORD *)(a1 + 304) )
    goto LABEL_52;
  if ( (v5 & 1) != 0 )
    goto LABEL_49;
LABEL_48:
  if ( *(_BYTE *)(a1 + 552) != 1 )
  {
LABEL_52:
    v30 = -1;
    goto LABEL_61;
  }
LABEL_49:
  v27 = v4 - *(_QWORD *)(a1 + 1120);
  v28 = 1000LL * v26;
  v25 = v28 >= v27;
  v29 = v28 - v27;
  if ( v29 != 0 && v25 )
  {
    if ( v29 <= ~v3 / 0xF4240 )
    {
      v30 = 1000000 * v29 + 1000000 * v4;
      goto LABEL_61;
    }
    goto LABEL_52;
  }
  v30 = 0;
LABEL_61:
  v32 = *(_QWORD *)(a1 + 296);
  if ( *(_BYTE *)(v32 + 212) == 1 && *(_BYTE *)(a1 + 1180) == 1 )
  {
    v33 = v4 - *(_QWORD *)(a1 + 1160);
    v34 = 1000LL * *(unsigned int *)(a1 + 1176);
    v25 = v34 >= v33;
    v35 = v34 - v33;
    if ( v35 != 0 && v25 )
      v36 = v35 <= ~v3 / 0xF4240 ? 1000000 * v4 + 1000000 * v35 : -1LL;
    else
      v36 = 0;
    if ( v30 >= v36 )
      v30 = v36;
  }
  if ( v30 != -1 )
  {
    if ( v30 )
      goto LABEL_104;
    if ( *(_BYTE *)(a1 + 408) )
    {
      v43 = a1 + 408;
      if ( (*(_BYTE *)(a1 + 409) & 1) != 0 )
        goto LABEL_113;
      v44 = 408;
      if ( !*(_QWORD *)(a1 + 520) )
      {
        v44 = 552;
        v43 = a1 + 552;
      }
      if ( (*(_BYTE *)(a1 + v44) & 1) != 0 )
      {
LABEL_113:
        if ( (*(_BYTE *)(v43 + 1) & 1) != 0 || *(_QWORD *)(v43 + 112) )
        {
          v45 = 180000;
          v46 = v4 - *(_QWORD *)(v43 + 8);
          if ( *(_BYTE *)(v32 + 212) )
          {
            v48 = *(_DWORD *)(v32 + 252);
            v47 = *(unsigned int *)(v32 + 256);
            if ( v47 )
              v49 = 0;
            else
              v49 = v48 == 0;
            v50 = 1000 * v47;
            if ( !v49 )
              v45 = v50;
          }
          if ( v46 < v45 && *(_QWORD *)(v43 + 56) < 0xFFFFFFFFFFFFDFFFLL )
            goto LABEL_104;
        }
      }
    }
    if ( (*(_BYTE *)(a1 + 1136) & 1) != 0 )
    {
      if ( v15 != -1 )
        return result;
      goto LABEL_104;
    }
    if ( v15 == -1 || (v5 & 1) != 0 )
    {
LABEL_104:
      if ( result >= v30 )
        return v30;
    }
  }
  return result;
}
