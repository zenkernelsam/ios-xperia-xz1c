// _magicsock_tick @ 0x1003a10a8
__int64 __fastcall magicsock_tick(__int64 result)
{
  __int64 v1; // x19
  __int64 v2; // x24
  __int64 (__fastcall *v3)(_QWORD); // x8
  uint64_t v4; // x0
  unsigned __int64 v5; // x20
  __int64 v6; // x22
  __int64 v7; // x26
  __int64 v8; // x21
  int v9; // w8
  __int64 v10; // x28
  unsigned __int64 v11; // x9
  bool v12; // cf
  unsigned __int64 v13; // x9
  __int64 v14; // x8
  __int64 v15; // x27
  __int64 v16; // x9
  __int64 v17; // x21
  __int16 v18; // w8
  __int64 v19; // x0
  int v20; // w21
  unsigned int v21; // w22
  __int64 v22; // x26
  _DWORD *v23; // x27
  __int16 v24; // w28
  unsigned __int64 v25; // x8
  int v26; // w4
  __int64 v27; // x9
  unsigned __int64 v28; // x10
  __int128 *v29; // x12
  int v30; // w13
  __int64 v31; // x11
  __int64 v32; // x12
  __int64 v33; // x0
  int v34; // w8
  __int64 v35; // x23
  __int64 v36; // x28
  __int64 (__fastcall *v37)(_QWORD); // x8
  _QWORD *v38; // [xsp+8h] [xbp-338h]
  _OWORD v39[7]; // [xsp+10h] [xbp-330h] BYREF
  __int64 v40; // [xsp+80h] [xbp-2C0h]
  _BYTE v41[32]; // [xsp+90h] [xbp-2B0h] BYREF
  _BYTE v42[80]; // [xsp+B0h] [xbp-290h] BYREF
  __int64 v43; // [xsp+100h] [xbp-240h]
  _WORD v44[16]; // [xsp+1C0h] [xbp-180h] BYREF
  __int128 v45[16]; // [xsp+1E0h] [xbp-160h] BYREF

  if ( !result )
    return result;
  v1 = result;
  v2 = result + 263824;
  v3 = *(__int64 (__fastcall **)(_QWORD))(result + 586152);
  v38 = (_QWORD *)(result + 586096);
  if ( v3 )
    v4 = v3(*(_QWORD *)(result + 586096));
  else
    v4 = wireguard_sys_now_ns();
  v5 = v4;
  v6 = 0;
  v7 = v1 + 265744;
  do
  {
    v8 = v7 + v6;
    if ( *(_BYTE *)(v7 + v6 - 256) == 1 )
    {
      v9 = *(_DWORD *)(v8 - 252);
      if ( v9 != 5 )
      {
        if ( v9 == 4 )
        {
          if ( *(_QWORD *)(v7 + v6 + 232) - 1LL < v5 )
            sub_1003A0E90(v1, v7 + v6 - 256);
        }
        else
        {
          v10 = v7 + v6;
          if ( *(_BYTE *)(v7 + v6 - 118) == 1 )
          {
            sub_1003A1EF4(v1, v7 + v6 - 256, v5);
            v9 = *(_DWORD *)(v8 - 252);
          }
          v11 = *(_QWORD *)(v10 + 208);
          v12 = v5 >= v11;
          v13 = v5 - v11;
          if ( !v12 )
            v13 = 0;
          if ( v9 == 1 )
          {
            if ( v13 >= 0x2540BE400LL )
              goto LABEL_22;
            v14 = *(_QWORD *)(v7 + v6 + 216);
            if ( !v14 || v5 - v14 >= 0xB2D05E00 )
              sub_1003A096C(v1);
          }
          else
          {
            if ( v13 > 0x6FC23ABFFLL || (v15 = v7 + v6, v16 = *(_QWORD *)(v7 + v6 + 232), v16 - 1 < v5) )
            {
LABEL_22:
              *(_DWORD *)(v8 - 252) = 5;
              *(_QWORD *)(v10 + 208) = v5;
              goto LABEL_23;
            }
            if ( v5 - *(_QWORD *)(v15 + 216) >= 0x77359400 )
            {
              if ( v9 == 3 )
              {
                v17 = v7 + v6;
                v18 = *(_WORD *)(v7 + v6 + 192);
                if ( v18 )
                {
                  memset(&v42[16], 0, 64);
                  *(_OWORD *)&v41[16] = 0u;
                  *(_OWORD *)v42 = 0u;
                  *(_OWORD *)v41 = 0u;
                  *(_DWORD *)v41 = 4;
                  v43 = 1;
                  *(_OWORD *)&v41[8] = *(_OWORD *)(v17 + 176);
                  *(_WORD *)&v41[24] = v18;
                  *(_DWORD *)v42 = *(_DWORD *)(v7 + v6);
                  v42[36] = *(_BYTE *)(v17 + 194);
                  *(_QWORD *)&v42[40] = v16;
                  *(_OWORD *)&v42[4] = *(_OWORD *)(v17 - 104);
                  *(_OWORD *)&v42[20] = *(_OWORD *)(v17 - 88);
                  sub_1002E7330(v17 + 195, 12);
                  v19 = disco_format_ping((__int64)v45, 0x2Eu, (__int64 *)(v17 + 195), (__int128 *)(v1 + 32), 0);
                  if ( v19 )
                    sub_1003A2200(v1, v41, v7 + v6 - 216, 0, v45, v19);
                  *(_QWORD *)(v15 + 216) = v5;
                }
              }
              else if ( v9 == 2 )
              {
                sub_1003A2040(v1, v7 + v6 - 256, v5);
              }
            }
          }
        }
      }
    }
LABEL_23:
    v6 += 496;
  }
  while ( v6 != 253952 );
  result = endpoint_peer_count(*(_QWORD *)v2);
  if ( (int)result < 1 )
    return result;
  v20 = result;
  v21 = 0;
  while ( 2 )
  {
    result = endpoint_get_peer_by_index(*(_QWORD *)v2, v21);
    if ( !result )
      goto LABEL_67;
    v22 = result;
    endpoint_age_out(result, v5, 0x45D964B800uLL);
    result = endpoint_get_best(v22);
    v23 = (_DWORD *)result;
    if ( result )
    {
      if ( *(_DWORD *)result != 3 && v5 - *(_QWORD *)(result + 88) < 0x4A817C801LL )
        goto LABEL_67;
    }
    v24 = *(_WORD *)(v22 + 4114);
    if ( !v24 )
      goto LABEL_56;
    v25 = *(unsigned int *)(v2 + 992);
    if ( (int)v25 < 1 || v5 - *(_QWORD *)(v22 + 3968) < 0x12A05F201LL )
      goto LABEL_56;
    v26 = 0;
    v27 = v2 + 32;
    v28 = 1;
    while ( 2 )
    {
      if ( *(_BYTE *)(v27 + 112) == 1 )
      {
        if ( *(_DWORD *)v27 == 2 )
        {
          v31 = v26;
          v45[v26] = *(_OWORD *)(v27 + 8);
          v32 = 24;
LABEL_48:
          v44[v31] = *(_WORD *)(v27 + v32);
          ++v26;
        }
        else if ( *(_DWORD *)v27 == 1 )
        {
          v29 = &v45[v26];
          *(_QWORD *)v29 = 0;
          v30 = *(_DWORD *)(v27 + 8);
          v31 = v26;
          *((_DWORD *)v29 + 2) = -65536;
          *((_DWORD *)v29 + 3) = v30;
          v32 = 12;
          goto LABEL_48;
        }
      }
      if ( v28 < v25 )
      {
        ++v28;
        v27 += 120;
        if ( v26 < 16 )
          continue;
      }
      break;
    }
    if ( v26 >= 1
      && (v33 = disco_format_call_me_maybe(v41, 0x122u, v45, v44, v26)) != 0
      && (memset(v39, 0, sizeof(v39)),
          LODWORD(v39[0]) = 3,
          v40 = 1,
          WORD4(v39[0]) = v24,
          (unsigned int)sub_10039F3C4(v1, v22, v41, v33, v39)) )
    {
      result = sub_10039F61C(v1, v22, 2, "sent CallMeMaybe", 0);
      *(_QWORD *)(v22 + 3968) = v5;
    }
    else
    {
      result = sub_10039F61C(v1, v22, 1, "failed to send CallMeMaybe", 0);
    }
LABEL_56:
    v34 = *(_DWORD *)(v22 + 3944);
    if ( v34 >= 1 )
    {
      v35 = 0;
      v36 = v22 + 104;
      do
      {
        if ( *(_DWORD *)v36 != 3 && v5 - *(_QWORD *)(v36 + 80) > 0x77359400 )
        {
          result = magicsock_send_disco_ping(v1, (_QWORD *)(v22 + 32), v36, 0);
          v34 = *(_DWORD *)(v22 + 3944);
        }
        ++v35;
        v36 += 120;
      }
      while ( v35 < v34 );
    }
    if ( !v23 || *v23 == 3 )
    {
      if ( *(_WORD *)(v22 + 4114) )
      {
        v37 = (__int64 (__fastcall *)(_QWORD))v38[6];
        if ( v37 )
          result = v37(*v38);
      }
    }
LABEL_67:
    if ( ++v21 != v20 )
      continue;
    return result;
  }
}
