// _magicsock_send_packet_with_options @ 0x10039ebbc
__int64 __fastcall magicsock_send_packet_with_options(
        __int64 *a1,
        unsigned __int8 *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5)
{
  __int64 v5; // x24
  _QWORD *v11; // x26
  __int64 (__fastcall *v12)(_QWORD); // x8
  uint64_t v13; // x0
  __int64 v14; // x20
  int v15; // w0
  __int64 (__fastcall *v16)(_QWORD, __int128 *, _QWORD, _QWORD, __int64, __int64); // x8
  int v17; // w0
  __int64 (__fastcall *v18)(_QWORD, __int128 *, _QWORD, __int64, __int64); // x8
  __int64 (__fastcall *v19)(_QWORD, _QWORD, char *, __int64, __int64); // x8
  int v20; // w21
  __int64 peer; // x0
  __int64 v22; // x22
  __int64 v23; // x8
  __int64 i; // x9
  __int64 v25; // x0
  bool v26; // zf
  __int64 v27; // x0
  __int64 v28; // x0
  __int64 v29; // x2
  __int64 v31; // x23
  int v32; // w9
  __int64 v33; // x8
  unsigned int (__fastcall *v34)(_QWORD, __int64); // x8
  const char *v35; // x2
  __int64 v37; // [xsp+20h] [xbp-1B0h]
  __int64 v38; // [xsp+28h] [xbp-1A8h]
  __int64 v39; // [xsp+30h] [xbp-1A0h]
  __int64 v40; // [xsp+38h] [xbp-198h]
  __int64 v41; // [xsp+40h] [xbp-190h]
  __int64 v42; // [xsp+48h] [xbp-188h]
  __int64 v43; // [xsp+50h] [xbp-180h]
  __int64 v44; // [xsp+58h] [xbp-178h]
  __int64 v45; // [xsp+60h] [xbp-170h]
  __int64 v46; // [xsp+68h] [xbp-168h]
  __int64 v47; // [xsp+70h] [xbp-160h]
  __int64 v48; // [xsp+78h] [xbp-158h]
  __int64 v49; // [xsp+80h] [xbp-150h]
  __int64 v50; // [xsp+88h] [xbp-148h]
  __int64 v51; // [xsp+90h] [xbp-140h]
  __int64 v52; // [xsp+98h] [xbp-138h]
  __int64 v53; // [xsp+A0h] [xbp-130h]
  int v54; // [xsp+A8h] [xbp-128h] BYREF
  __int128 v55; // [xsp+ACh] [xbp-124h] BYREF
  unsigned __int16 v56; // [xsp+BCh] [xbp-114h]
  __int64 v57; // [xsp+C0h] [xbp-110h]
  unsigned __int8 v58; // [xsp+C8h] [xbp-108h]
  _QWORD __str[3]; // [xsp+D0h] [xbp-100h] BYREF
  unsigned __int16 v60; // [xsp+E8h] [xbp-E8h]
  __int16 v61; // [xsp+EAh] [xbp-E6h]
  _BYTE v62[20]; // [xsp+ECh] [xbp-E4h]
  __int128 v63; // [xsp+100h] [xbp-D0h]
  __int128 v64; // [xsp+110h] [xbp-C0h]
  __int128 v65; // [xsp+120h] [xbp-B0h]
  __int128 v66; // [xsp+130h] [xbp-A0h]
  __int64 v67; // [xsp+140h] [xbp-90h]

  v5 = 0;
  if ( !a1 || !a2 || !a3 )
    return v5;
  v11 = a1 + 73262;
  v12 = (__int64 (__fastcall *)(_QWORD))a1[73269];
  if ( v12 )
    v13 = v12(*v11);
  else
    v13 = wireguard_sys_now_ns();
  v14 = v13;
  v15 = sub_10039E45C(a1, a2, &v54, a5);
  v5 = 0;
  if ( v15 > 2 )
  {
    if ( v15 != 3 )
    {
      if ( v15 != 4 )
        return v5;
      v61 = 0;
      v65 = 0u;
      v66 = 0u;
      v63 = 0u;
      v64 = 0u;
      *(_OWORD *)&v62[4] = 0u;
      __str[0] = 4;
      v67 = 257;
      *(_OWORD *)&__str[1] = v55;
      v60 = v56;
      *(_QWORD *)v62 = v57;
      BYTE4(v64) = v58;
      v17 = sub_1003A01DC(a1, __str, 31250, 0, a3, a4);
      goto LABEL_19;
    }
    v19 = (__int64 (__fastcall *)(_QWORD, _QWORD, char *, __int64, __int64))v11[5];
    if ( v19 )
    {
      v17 = v19(*v11, (unsigned __int16)v55, (char *)&v55 + 2, a3, a4);
      goto LABEL_19;
    }
  }
  else if ( v15 == 1 )
  {
    v18 = (__int64 (__fastcall *)(_QWORD, __int128 *, _QWORD, __int64, __int64))v11[1];
    if ( v18 )
    {
      v17 = v18(*v11, &v55, WORD2(v55), a3, a4);
      goto LABEL_19;
    }
  }
  else
  {
    if ( v15 != 2 )
      return v5;
    v16 = (__int64 (__fastcall *)(_QWORD, __int128 *, _QWORD, _QWORD, __int64, __int64))v11[3];
    if ( v16 )
    {
      v17 = v16(*v11, &v55, v56, (unsigned int)v57, a3, a4);
LABEL_19:
      v20 = v17;
      goto LABEL_21;
    }
  }
  v20 = 0;
LABEL_21:
  peer = endpoint_get_peer(a1[32978], a2);
  v22 = peer;
  if ( peer )
  {
    v23 = *(unsigned int *)(peer + 3944);
    if ( (int)v23 >= 1 )
    {
      for ( i = 0; 120 * v23 != i; i += 120 )
      {
        v25 = v22 + i;
        if ( v54 > 2 )
        {
          if ( v54 == 3 )
          {
            if ( *(_DWORD *)(v25 + 104) == 3 && *(unsigned __int16 *)(v22 + i + 112) == (unsigned __int16)v55 )
              goto LABEL_76;
          }
          else if ( v54 == 4 && *(_DWORD *)(v25 + 104) == 4 )
          {
            v27 = v22 + i;
            if ( *(unsigned __int8 *)(v22 + i + 172) == v58
              && *(unsigned __int16 *)(v27 + 128) == v56
              && *(_DWORD *)(v22 + i + 136) == HIDWORD(v57) )
            {
              v29 = *(_QWORD *)(v27 + 112);
              v28 = *(_QWORD *)(v27 + 120);
              if ( v29 == (_QWORD)v55 && v28 == *((_QWORD *)&v55 + 1) )
              {
LABEL_76:
                v33 = v22 + i;
LABEL_57:
                v31 = v33 + 104;
                goto LABEL_58;
              }
            }
          }
        }
        else if ( v54 == 1 )
        {
          if ( *(_DWORD *)(v25 + 104) == 1
            && __PAIR64__(*(unsigned __int16 *)(v22 + i + 116), *(_DWORD *)(v22 + i + 112)) == __PAIR64__(
                                                                                                 WORD2(v55),
                                                                                                 v55) )
          {
            goto LABEL_76;
          }
        }
        else if ( v54 == 2 && *(_DWORD *)(v25 + 104) == 2 )
        {
          v26 = *(_QWORD *)(v22 + i + 112) == (_QWORD)v55 && *(_QWORD *)(v22 + i + 120) == *((_QWORD *)&v55 + 1);
          if ( v26 && *(unsigned __int16 *)(v22 + i + 128) == v56 && *(_DWORD *)(v22 + i + 132) == (_DWORD)v57 )
            goto LABEL_76;
        }
      }
    }
    v31 = 0;
    v32 = *(_DWORD *)(v22 + 3948);
    if ( (v32 & 0x80000000) == 0 && v32 < (int)v23 )
    {
      v33 = v22 + 120LL * (unsigned int)v32;
      goto LABEL_57;
    }
LABEL_58:
    if ( v20 )
      goto LABEL_59;
LABEL_62:
    if ( v31 )
    {
      if ( *(_DWORD *)v31 != 3 )
      {
        endpoint_send_result(v31, 0, v14);
        *(_BYTE *)(v31 + 113) = 0;
        if ( v22 )
          *(_DWORD *)(v22 + 3948) = -1;
      }
    }
    if ( !v11[8] )
      return 0;
    v34 = (unsigned int (__fastcall *)(_QWORD, __int64))v11[9];
    if ( v34 )
    {
      if ( !v34(*v11, 1) )
        return 0;
    }
    if ( v54 > 2 )
    {
      if ( v54 == 3 )
      {
        snprintf((char *)__str, 0xA0u, "magicsock: peer %02x%02x%02x%02x send failed on DERP derp://%u");
        goto LABEL_81;
      }
      if ( v54 == 4 )
      {
        snprintf((char *)__str, 0xA0u, "magicsock: peer %02x%02x%02x%02x send failed on peer relay vni %u");
LABEL_81:
        ((void (__fastcall *)(_QWORD, __int64, _QWORD *))v11[8])(*v11, 1, __str);
        return 0;
      }
    }
    else
    {
      if ( v54 == 1 )
      {
        v40 = BYTE3(v55);
        v41 = WORD2(v55);
        v38 = BYTE1(v55);
        v39 = BYTE2(v55);
        v37 = (unsigned __int8)v55;
        v35 = "magicsock: peer %02x%02x%02x%02x send failed on direct %u.%u.%u.%u:%u";
        goto LABEL_79;
      }
      if ( v54 == 2 )
      {
        v52 = HIBYTE(v55);
        v53 = v56;
        v50 = BYTE13(v55);
        v51 = BYTE14(v55);
        v48 = BYTE11(v55);
        v49 = BYTE12(v55);
        v46 = BYTE9(v55);
        v47 = BYTE10(v55);
        v44 = BYTE7(v55);
        v45 = BYTE8(v55);
        v42 = BYTE5(v55);
        v43 = BYTE6(v55);
        v40 = BYTE3(v55);
        v41 = BYTE4(v55);
        v38 = BYTE1(v55);
        v39 = BYTE2(v55);
        v37 = (unsigned __int8)v55;
        v35 = "magicsock: peer %02x%02x%02x%02x send failed on direct [%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%"
              "02x:%02x%02x:%02x%02x]:%u";
LABEL_79:
        snprintf(
          (char *)__str,
          0xA0u,
          v35,
          *a2,
          a2[1],
          a2[2],
          a2[3],
          v37,
          v38,
          v39,
          v40,
          v41,
          v42,
          v43,
          v44,
          v45,
          v46,
          v47,
          v48,
          v49,
          v50,
          v51,
          v52,
          v53);
        goto LABEL_81;
      }
    }
    snprintf((char *)__str, 0xA0u, "magicsock: peer %02x%02x%02x%02x send failed with no path");
    goto LABEL_81;
  }
  v31 = 0;
  if ( !v20 )
    goto LABEL_62;
LABEL_59:
  ++v11[10];
  v5 = 1;
  if ( v31 )
    endpoint_send_result(v31, 1, v14);
  return v5;
}
