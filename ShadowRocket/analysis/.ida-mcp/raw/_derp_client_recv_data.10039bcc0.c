// _derp_client_recv_data @ 0x10039bcc0
__int64 __fastcall derp_client_recv_data(
        __int64 a1,
        __int64 __src,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 *a6,
        _BYTE *a7)
{
  size_t v10; // x25
  char *v11; // x24
  __int64 v13; // x8
  size_t v14; // x26
  unsigned __int8 *v15; // x25
  unsigned __int64 v16; // x8
  __int64 v17; // x24
  int v18; // w9
  int v19; // w10
  int v20; // w11
  unsigned int v21; // w12
  unsigned int v22; // w22
  int v23; // w8
  size_t v24; // x3
  unsigned __int64 v25; // x9
  _OWORD *v26; // x2
  unsigned __int64 v27; // x0
  __int64 v28; // x26
  unsigned __int64 v29; // x27
  bool v30; // cf
  __int64 v31; // x3
  __int128 v32; // q1
  void (__fastcall *v33)(_QWORD, _BYTE *, __int64, __int64); // x8
  __int128 v34; // q1
  void (__fastcall *v35)(_QWORD, _BYTE *, bool); // x9
  unsigned __int64 v36; // x27
  _OWORD *v38; // [xsp+10h] [xbp-1A0h]
  _DWORD v40[2]; // [xsp+20h] [xbp-190h] BYREF
  _OWORD *v41; // [xsp+28h] [xbp-188h]
  _BYTE v42[252]; // [xsp+30h] [xbp-180h] BYREF
  _BYTE v43[32]; // [xsp+130h] [xbp-80h] BYREF

  v10 = a3;
  v11 = (char *)__src;
  *a6 = 0;
  if ( a7 )
    *a7 = 0;
  if ( *(_DWORD *)a1 == 1 )
  {
    *(_QWORD *)v42 = 0;
    if ( !(unsigned int)derp_check_http_upgrade_response(__src, a3, v42) )
      return 0;
    *(_DWORD *)a1 = 2;
    v11 += *(_QWORD *)v42;
    v10 -= *(_QWORD *)v42;
    if ( a7 )
      *a7 = 1;
  }
  v13 = *(_QWORD *)(a1 + 65672);
  if ( v13 + v10 <= 0x10005 )
    v14 = v10;
  else
    v14 = 65541 - v13;
  v15 = (unsigned __int8 *)(a1 + 128);
  memcpy((void *)(a1 + 128 + v13), v11, v14);
  v16 = v14 + *(_QWORD *)(a1 + 65672);
  *(_QWORD *)(a1 + 65672) = v16;
  if ( v16 >= 5 )
  {
    v17 = 0;
    v38 = (_OWORD *)(a1 + 133);
    while ( 1 )
    {
      v18 = *(unsigned __int8 *)(a1 + 129);
      v19 = *(unsigned __int8 *)(a1 + 130);
      v20 = *(unsigned __int8 *)(a1 + 131);
      v21 = *(unsigned __int8 *)(a1 + 132);
      v22 = ((v18 << 24) | (v19 << 16) | (v20 << 8) | v21) + 5;
      if ( (unsigned __int64)v22 - 1 >= v16 )
        return v17;
      if ( v22 >= 5uLL )
        break;
LABEL_48:
      memmove((void *)(a1 + 128), &v15[v22], v16 - v22);
      v16 = *(_QWORD *)(a1 + 65672) - v22;
      *(_QWORD *)(a1 + 65672) = v16;
      v17 = (unsigned int)v17 + v22;
      if ( v16 < 5 )
        return v17;
    }
    v23 = *v15;
    v24 = (v18 << 24) | (v19 << 16) | (v20 << 8) | v21;
    v40[0] = v23;
    v40[1] = v24;
    v25 = (unsigned int)(v24 + 5);
    if ( v22 >= v25 )
      v26 = (_OWORD *)(a1 + 133);
    else
      v26 = 0;
    v41 = v26;
    if ( a7 && ((unsigned int)v23 > 0x14 || ((1 << v23) & 0x1C0040) == 0) )
      *a7 = 1;
    v27 = 0;
    v28 = *a6;
    v29 = a5 - *a6;
    if ( v23 > 7 )
    {
      if ( (unsigned int)(v23 - 8) >= 2 )
      {
        if ( v23 == 18 )
          v27 = derp_build_pong((_BYTE *)(a4 + v28), a5 - *a6, v26, v24);
        goto LABEL_47;
      }
      if ( v22 >= v25 && (unsigned int)v24 >= 0x20 )
      {
        v34 = v26[1];
        *(_OWORD *)v42 = *v26;
        *(_OWORD *)&v42[16] = v34;
        v35 = *(void (__fastcall **)(_QWORD, _BYTE *, bool))(a1 + 112);
        if ( v35 )
          v35(*(_QWORD *)(a1 + 120), v42, v23 == 9);
      }
      goto LABEL_46;
    }
    switch ( v23 )
    {
      case 1:
        if ( *(_DWORD *)a1 != 2 || !(unsigned int)derp_parse_server_key((__int64)v40, (_OWORD *)(a1 + 68)) )
        {
LABEL_46:
          v27 = 0;
          break;
        }
        *(_DWORD *)&v42[32] = 0x10000;
        memset(&v42[1], 0, 32);
        v42[0] = 2;
        *(_DWORD *)a1 = 3;
        v27 = derp_build_client_info(a4 + v28, v29, a1 + 4, (__int128 *)(a1 + 36), a1 + 68, (__int64)v42);
        break;
      case 3:
        v27 = 0;
        if ( *(_DWORD *)a1 != 3 || v22 < v25 || (unsigned int)v24 < 0x28 )
          break;
        v36 = (unsigned int)(v24 - 24);
        sub_10039B72C(v43, a1 + 4, a1 + 68);
        if ( (unsigned int)v36 <= 0x110
          && (unsigned int)wireguard_xsalsa20poly1305_decrypt(
                             v42,
                             (int8x16_t *)(a1 + 157),
                             v36,
                             (__int64)v38,
                             (__int64)v43) )
        {
          *(_DWORD *)a1 = 4;
        }
        sub_1002DC078(v43, 32);
        sub_1002DC078(v42, 256);
        goto LABEL_46;
      case 5:
        if ( v22 >= v25 )
        {
          v30 = (unsigned int)v24 >= 0x20;
          v31 = (unsigned int)(v24 - 32);
          if ( v30 )
          {
            v32 = *(_OWORD *)(a1 + 149);
            *(_OWORD *)v42 = *v38;
            *(_OWORD *)&v42[16] = v32;
            v33 = *(void (__fastcall **)(_QWORD, _BYTE *, __int64, __int64))(a1 + 104);
            if ( v33 )
              v33(*(_QWORD *)(a1 + 120), v42, a1 + 165, v31);
          }
        }
        goto LABEL_46;
    }
LABEL_47:
    *a6 += v27;
    v16 = *(_QWORD *)(a1 + 65672);
    goto LABEL_48;
  }
  return 0;
}
