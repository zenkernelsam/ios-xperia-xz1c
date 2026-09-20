// _magicsock_handle_disco @ 0x10039daf4
__int64 __fastcall magicsock_handle_disco(__int64 a1, __int64 a2, __int64 a3, unsigned __int64 a4)
{
  __int64 result; // x0
  __int64 peer_by_disco; // x0
  __int64 v10; // x20
  bool v11; // w8
  const char *v12; // x1
  __int64 v13; // x0
  _OWORD *v14; // x2
  const char *v15; // x1
  _OWORD *v16; // x22
  _QWORD *v17; // x23
  __int64 (__fastcall *v18)(_QWORD); // x8
  __int64 v19; // x21
  __int64 (__fastcall *v20)(_QWORD); // x8
  uint64_t v21; // x0
  int v22; // w8
  __int64 v23; // x2
  __int64 v24; // x1
  __int64 v25; // x0
  __int64 v26; // x3
  __int64 (__fastcall *v27)(_QWORD); // x8
  uint64_t v28; // x0
  __int64 (__fastcall *v29)(_QWORD); // x8
  uint64_t v30; // x0
  __int64 (__fastcall *v31)(_QWORD); // x8
  uint64_t v32; // x0
  __int64 v33; // x25
  unsigned __int16 *v34; // x26
  int *v35; // x22
  __int64 v36; // x23
  unsigned int v37; // t1
  __int64 v38; // x0
  int *v39; // x1
  __int64 v40; // x2
  __int64 v41; // x3
  __int64 v42; // x0
  unsigned __int64 v43; // x22
  __int64 v44; // x9
  __int64 v45; // x23
  int v46; // w8
  __int64 v47; // x9
  __int64 v48; // x10
  int v49; // w10
  int v50; // w11
  __int64 v52; // x10
  __int64 v53; // x10
  __int64 v54; // x11
  const char *v56; // x3
  __int64 v57; // x0
  __int64 v58; // x1
  __int64 v59; // x2
  __int64 v60; // x4
  int v61; // w9
  __int64 v62; // x8
  unsigned int v63; // w4
  unsigned __int64 v64; // x0
  unsigned __int64 v65; // x0
  unsigned __int64 v66; // x22
  int v67; // w8
  void (__fastcall *v68)(_QWORD, __int64, _QWORD, _BYTE *, unsigned __int64); // x8
  __int64 (__fastcall *v69)(_QWORD); // x9
  __int64 v70; // x21
  __int64 v71; // x0
  bool v72; // zf
  bool v73; // zf
  __int64 v75; // x8
  __int64 v76; // x8
  void (__fastcall *v77)(_QWORD, __int64, _QWORD, _QWORD, _BYTE *, unsigned __int64); // x8
  __int64 (__fastcall *v78)(_QWORD); // x9
  void (__fastcall *v79)(_QWORD, _QWORD, __int64, _BYTE *, unsigned __int64); // x8
  __int64 v80; // x0
  unsigned __int64 v81; // [xsp+0h] [xbp-BA0h] BYREF
  _BYTE v82[120]; // [xsp+8h] [xbp-B98h] BYREF
  _BYTE v83[256]; // [xsp+80h] [xbp-B20h] BYREF
  __int128 v84; // [xsp+180h] [xbp-A20h] BYREF
  char v85[64]; // [xsp+198h] [xbp-A08h] BYREF
  _BYTE v86[8]; // [xsp+1D8h] [xbp-9C8h] BYREF
  __int64 v87; // [xsp+1E0h] [xbp-9C0h] BYREF
  int v88; // [xsp+1ECh] [xbp-9B4h] BYREF
  __int64 v89; // [xsp+2E0h] [xbp-8C0h] BYREF
  int v90; // [xsp+300h] [xbp-8A0h]
  unsigned __int8 v91[2048]; // [xsp+308h] [xbp-898h] BYREF
  _OWORD v92[2]; // [xsp+B08h] [xbp-98h] BYREF
  _OWORD v93[2]; // [xsp+B28h] [xbp-78h] BYREF

  result = 0;
  if ( !a1 || !a2 || !a3 )
    return result;
  if ( (disco_get_sender_key(a3, a4, v93) & 1) == 0 )
  {
    v12 = "missing sender key";
    v13 = a1;
    v14 = 0;
LABEL_9:
    sub_10039F73C(v13, v12, v14, a2, a4);
    return 0;
  }
  peer_by_disco = endpoint_get_peer_by_disco(*(_QWORD *)(a1 + 263824), v93);
  v10 = peer_by_disco;
  if ( *(_DWORD *)(a2 + 4) == 4 )
  {
    v11 = sub_10039F970(a1, v93, *(unsigned int *)(a2 + 28)) != 0;
    if ( v10 )
      goto LABEL_14;
  }
  else
  {
    v11 = 0;
    if ( peer_by_disco )
      goto LABEL_14;
  }
  if ( !v11 )
  {
    v15 = "unknown sender";
LABEL_21:
    sub_10039F73C(a1, v15, v93, a2, a4);
    return 1;
  }
LABEL_14:
  if ( v10 )
  {
    if ( (*(_BYTE *)(v10 + 96) & 1) == 0 )
    {
      wireguard_nacl_box_precompute((_OWORD *)(v10 + 64), a1 + 64, v10 + 32);
      *(_BYTE *)(v10 + 96) = 1;
    }
    v16 = (_OWORD *)(v10 + 64);
  }
  else
  {
    v16 = v92;
    wireguard_nacl_box_precompute(v92, a1 + 64, (__int64)v93);
  }
  if ( a4 >= 0x84F )
  {
    v15 = "frame too large";
    goto LABEL_21;
  }
  if ( (disco_decrypt_packet(a3, a4, (__int64)v16, v91, &v81) & 1) == 0 )
  {
    v12 = "decrypt failed";
LABEL_35:
    v14 = v93;
    v13 = a1;
    goto LABEL_9;
  }
  if ( (disco_parse_message(v91, v81, (__int64)v86) & 1) == 0 )
  {
    v12 = "parse failed";
    goto LABEL_35;
  }
  result = 0;
  v17 = (_QWORD *)(a1 + 586096);
  if ( v86[0] > 4u )
  {
    switch ( v86[0] )
    {
      case 5:
        v27 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
        if ( v27 )
          v28 = v27(*v17);
        else
          v28 = wireguard_sys_now_ns();
        return sub_10039FDA8(a1, v93, a2, &v87, v28);
      case 7:
        v31 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
        if ( v31 )
          v32 = v31(*v17);
        else
          v32 = wireguard_sys_now_ns();
        return sub_10039FBC8(a1, v10, a2, &v87, v32);
      case 9:
        v20 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
        if ( v20 )
          v21 = v20(*v17);
        else
          v21 = wireguard_sys_now_ns();
        return sub_10039F9E8(a1, v10, a2, &v87, v21);
    }
    return result;
  }
  if ( v86[0] == 1 )
  {
    v22 = *(_DWORD *)(a2 + 4);
    if ( v10 || v22 != 4 )
    {
      if ( v10 )
      {
        if ( v22 > 2 )
        {
          if ( v22 == 3 )
          {
            v56 = "received disco ping over DERP";
            v57 = a1;
            v58 = v10;
            v59 = 3;
          }
          else
          {
            if ( v22 != 4 )
              goto LABEL_111;
            v56 = "received disco ping over peer relay";
            v57 = a1;
            v58 = v10;
            v59 = 2;
          }
          v60 = 0;
          goto LABEL_110;
        }
        if ( v22 == 1 )
        {
          endpoint_add_ipv4(v10, (_DWORD *)(a2 + 8), *(unsigned __int16 *)(a2 + 12));
          v23 = *(unsigned __int16 *)(a2 + 12);
          v24 = a2 + 8;
          v25 = v10;
          v26 = 0;
          goto LABEL_107;
        }
        if ( v22 == 2 )
        {
          endpoint_add_ipv6(v10, a2 + 8, *(unsigned __int16 *)(a2 + 24), 0);
          v23 = *(unsigned __int16 *)(a2 + 24);
          v24 = a2 + 8;
          v25 = v10;
          v26 = 1;
LABEL_107:
          v60 = sub_10039FF9C(v25, v24, v23, v26);
          v56 = "received disco ping from";
          v57 = a1;
          v58 = v10;
          v59 = 2;
LABEL_110:
          sub_10039F61C(v57, v58, v59, v56, v60);
          v22 = *(_DWORD *)(a2 + 4);
        }
      }
LABEL_111:
      v84 = 0u;
      if ( v22 == 4 || v22 == 2 )
      {
        v84 = *(_OWORD *)(a2 + 8);
        v62 = 24;
      }
      else
      {
        if ( v22 != 1 )
        {
          v63 = 0;
          goto LABEL_118;
        }
        *(_QWORD *)&v84 = 0;
        v61 = *(_DWORD *)(a2 + 8);
        DWORD2(v84) = -65536;
        HIDWORD(v84) = v61;
        v62 = 12;
      }
      v63 = *(unsigned __int16 *)(a2 + v62);
LABEL_118:
      v64 = disco_format_pong((__int64)v85, 0x40u, &v87, &v84, v63);
      if ( !v64 )
        return 1;
      v65 = disco_encrypt_packet((__int64)v83, 0x100u, v85, v64, (__int64)v16, (__int128 *)(a1 + 96));
      if ( !v65 )
        return 1;
      v66 = v65;
      v67 = *(_DWORD *)(a2 + 4);
      if ( v67 == 1 )
      {
        v68 = *(void (__fastcall **)(_QWORD, __int64, _QWORD, _BYTE *, unsigned __int64))(a1 + 586104);
        if ( !v68 || (*(_BYTE *)(a1 + 520473) & 1) != 0 )
          return 1;
        v69 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586112);
        if ( !v69 )
        {
LABEL_126:
          v68(*v17, a2 + 8, *(unsigned __int16 *)(a2 + 12), v83, v66);
          return 1;
        }
        if ( (v69(*v17) & 1) != 0 )
        {
          v68 = *(void (__fastcall **)(_QWORD, __int64, _QWORD, _BYTE *, unsigned __int64))(a1 + 586104);
          goto LABEL_126;
        }
        v67 = *(_DWORD *)(a2 + 4);
      }
      if ( v67 == 2 )
      {
        v77 = *(void (__fastcall **)(_QWORD, __int64, _QWORD, _QWORD, _BYTE *, unsigned __int64))(a1 + 586120);
        if ( !v77 || (*(_BYTE *)(a1 + 520473) & 1) != 0 )
          return 1;
        v78 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586128);
        if ( !v78 )
        {
LABEL_152:
          v77(*v17, a2 + 8, *(unsigned __int16 *)(a2 + 24), 0, v83, v66);
          return 1;
        }
        if ( (v78(*v17) & 1) != 0 )
        {
          v77 = *(void (__fastcall **)(_QWORD, __int64, _QWORD, _QWORD, _BYTE *, unsigned __int64))(a1 + 586120);
          goto LABEL_152;
        }
        v67 = *(_DWORD *)(a2 + 4);
      }
      if ( v67 == 4 )
      {
        v80 = sub_1003A0048(a1, v10, a2);
        if ( v80 && (unsigned int)sub_1003A014C(v80, a2, v82) )
          sub_1003A01DC(a1, v82, 31249, 0, v83, v66);
      }
      else if ( v67 == 3 )
      {
        v79 = *(void (__fastcall **)(_QWORD, _QWORD, __int64, _BYTE *, unsigned __int64))(a1 + 586136);
        if ( v79 )
          v79(*v17, *(unsigned __int16 *)(a2 + 8), a2 + 10, v83, v66);
      }
      return 1;
    }
    return 0;
  }
  if ( v86[0] != 2 )
  {
    if ( v86[0] == 3 )
    {
      if ( !v10 )
        return 1;
      v18 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
      v19 = v18 ? v18(*(_QWORD *)(a1 + 586096)) : 0LL;
      sub_10039F61C(a1, v10, 2, "received CallMeMaybe", 0);
      if ( v90 < 1 )
        return 1;
      v33 = 0;
      v34 = (unsigned __int16 *)&v89;
      v35 = &v88;
      do
      {
        v37 = *v34++;
        v36 = v37;
        if ( *(_QWORD *)(v35 - 3) | (unsigned int)*(v35 - 1) ^ 0xFFFF0000LL )
        {
          endpoint_add_ipv6(v10, (__int64)(v35 - 3), v36, 0);
          v38 = v10;
          v39 = v35 - 3;
          v40 = v36;
          v41 = 1;
        }
        else
        {
          endpoint_add_ipv4(v10, v35, v36);
          v38 = v10;
          v39 = v35;
          v40 = v36;
          v41 = 0;
        }
        v42 = sub_10039FF9C(v38, v39, v40, v41);
        if ( v42 && (!v19 || (unsigned __int64)(v19 - *(_QWORD *)(v42 + 80)) >= 0x77359401) )
          magicsock_send_disco_ping(a1, v10 + 32, v42, 0);
        ++v33;
        v35 += 4;
        result = 1;
      }
      while ( v33 < v90 );
    }
    return result;
  }
  ++*(_QWORD *)(a1 + 586200);
  if ( !v10 )
    return 1;
  v29 = *(__int64 (__fastcall **)(_QWORD))(a1 + 586152);
  v30 = v29 ? v29(*v17) : wireguard_sys_now_ns();
  v43 = v30;
  if ( *(_DWORD *)(a2 + 4) == 4 && (sub_1003A0348(a1, v10, a2, &v87, v30) & 1) != 0 )
    return 1;
  v44 = *(unsigned int *)(v10 + 3944);
  if ( (int)v44 < 1 )
    goto LABEL_102;
  v45 = 0;
  v46 = *(_DWORD *)(a2 + 4);
  v47 = 120 * v44;
  while ( 1 )
  {
    v48 = v10 + v45;
    if ( v46 == 4 )
      break;
    if ( v46 == 2 )
    {
      if ( *(_DWORD *)(v48 + 104) != 2 )
        goto LABEL_101;
      if ( *(_QWORD *)(v10 + v45 + 112) != *(_QWORD *)(a2 + 8) || *(_QWORD *)(v10 + v45 + 120) != *(_QWORD *)(a2 + 16) )
        goto LABEL_101;
      v49 = *(unsigned __int16 *)(v10 + v45 + 128);
      v50 = *(unsigned __int16 *)(a2 + 24);
    }
    else
    {
      if ( v46 != 1 || *(_DWORD *)(v48 + 104) != 1 || *(_DWORD *)(v10 + v45 + 112) != *(_DWORD *)(a2 + 8) )
        goto LABEL_101;
      v49 = *(unsigned __int16 *)(v10 + v45 + 116);
      v50 = *(unsigned __int16 *)(a2 + 12);
    }
    if ( v49 == v50 )
      goto LABEL_127;
LABEL_101:
    v45 += 120;
    if ( v47 == v45 )
      goto LABEL_102;
  }
  if ( *(_DWORD *)(v48 + 104) != 4 )
    goto LABEL_101;
  v52 = v10 + v45;
  if ( *(_DWORD *)(v10 + v45 + 136) != *(_DWORD *)(a2 + 28)
    || *(unsigned __int16 *)(v52 + 128) != *(unsigned __int16 *)(a2 + 24)
    || *(unsigned __int8 *)(v10 + v45 + 172) != *(unsigned __int8 *)(a2 + 32) )
  {
    goto LABEL_101;
  }
  v54 = *(_QWORD *)(v52 + 112);
  v53 = *(_QWORD *)(v52 + 120);
  if ( v54 != *(_QWORD *)(a2 + 8) || v53 != *(_QWORD *)(a2 + 16) )
    goto LABEL_101;
LABEL_127:
  v70 = v10 + v45;
  endpoint_pong_recv(v10 + v45 + 104, v43);
  if ( *(_DWORD *)(v10 + v45 + 104) == 4 )
  {
    v71 = sub_1003A0484(a1, v10, v70 + 140);
    if ( v71 )
    {
      if ( *(_DWORD *)(v71 + 4) == 4 && *(_DWORD *)(v71 + 256) == *(_DWORD *)(v10 + v45 + 136) )
      {
        v72 = *(_QWORD *)(v71 + 152) == *(_QWORD *)(v70 + 140) && *(_QWORD *)(v71 + 160) == *(_QWORD *)(v70 + 148);
        v73 = v72 && *(_QWORD *)(v71 + 168) == *(_QWORD *)(v70 + 156);
        if ( v73 && *(_QWORD *)(v71 + 176) == *(_QWORD *)(v70 + 164) )
        {
          v75 = *(_QWORD *)(v71 + 272);
          if ( !__CFADD__(v43, v75) )
          {
            v76 = v75 + v43;
            *(_QWORD *)(v71 + 488) = v76;
            *(_QWORD *)(v10 + v45 + 176) = v76;
          }
        }
      }
    }
  }
  sub_10039F61C(a1, v10, 2, "received disco pong from", v70 + 104);
LABEL_102:
  endpoint_select_best(v10);
  return 1;
}
