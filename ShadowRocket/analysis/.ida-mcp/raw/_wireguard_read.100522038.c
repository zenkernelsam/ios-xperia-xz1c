// _wireguard_read @ 0x100522038
__int64 __fastcall wireguard_read(__int64 a1, __int64 a2, unsigned int a3, unsigned __int8 *a4)
{
  __int64 v7; // x21
  __int64 peer_keypair_for_idx; // x0
  __int64 v9; // x22
  __int64 v10; // x0
  __int64 v11; // x8
  __int64 v12; // x8
  int v13; // w9
  bool v14; // zf
  __int64 v15; // x1
  __int64 v16; // x24
  __int64 v17; // x23
  __int64 v18; // x26
  unsigned int v19; // w0
  __int64 v20; // x8
  __int64 v21; // x9
  unsigned __int64 v22; // x8
  __int64 v23; // x1
  __int64 v24; // x20
  __int64 v26; // x0
  __int64 v27; // x0
  __int64 v28; // x0
  __int64 v29; // x0
  __int64 v30; // x0
  __int64 started; // x0
  __int64 v32; // x0
  __int64 v33; // x0
  __int64 v34; // x0
  __int64 v35; // x0
  int v36; // w23
  __int64 v37; // x0
  __int64 v38; // x8
  int v39; // w10
  unsigned __int64 v40; // x22
  unsigned __int64 v41; // x9
  unsigned int v42; // w9
  __int64 v43; // x3
  __int64 v44; // x2
  int v45; // w0
  unsigned int v46; // w8
  bool v48; // zf
  unsigned __int64 v49; // x1

  v7 = a3;
  switch ( (unsigned int)wireguard_get_message_type(a1, a2, a3) )
  {
    case 1u:
      v27 = sub_1003ACA10();
      if ( !(unsigned int)wireguard_check_mac1(v27) )
        return 2;
      if ( *(_BYTE *)(a1 + 1185) == 1 )
      {
        v28 = sub_1003ACA10();
        if ( (sub_1003ACA2C(v28) & 1) == 0 )
        {
          if ( (*(_BYTE *)(a1 + 276) & 1) != 0 )
            return 0;
          v43 = *(unsigned int *)(a2 + 4);
          v44 = a2 + 116;
          goto LABEL_80;
        }
      }
      v29 = sub_1003ACA10();
      v30 = wireguard_process_initiation_message(v29);
      if ( (_DWORD)v30 )
      {
        sub_1003ACA1C(v30);
        if ( v14 )
          *(_BYTE *)(a1 + 1182) = 0;
        if ( (unsigned int)wireguard_create_handshake_response(a1, a4) )
        {
          started = wireguard_start_session(a1, 0);
          sub_1003ACA1C(started);
          if ( v14 )
            *(_BYTE *)(a1 + 1180) = 0;
          return 1;
        }
      }
      return 2;
    case 2u:
      v32 = sub_1003ACA10();
      if ( !(unsigned int)wireguard_check_mac1(v32) )
        return 2;
      if ( *(_BYTE *)(a1 + 1185) == 1 && (v33 = sub_1003ACA10(), (sub_1003ACA2C(v33) & 1) == 0) )
      {
        if ( (*(_BYTE *)(a1 + 276) & 1) != 0 )
          return 0;
        v43 = *(unsigned int *)(a2 + 4);
        v44 = a2 + 60;
LABEL_80:
        wireguard_create_cookie_reply(a1, a4, v44, v43, 0, 0);
      }
      else
      {
        v34 = sub_1003ACA10();
        if ( !(unsigned int)wireguard_process_handshake_response(v34) )
          return 2;
        v24 = 1;
        v35 = wireguard_start_session(a1, 1);
        *(_BYTE *)(a1 + 1137) = 0;
        *(_DWORD *)(a1 + 1140) = 0;
        sub_1003ACA1C(v35);
        if ( !v14 )
          return v24;
        *(_BYTE *)(a1 + 1182) = 0;
      }
      return 1;
    case 3u:
      v26 = sub_1003ACA10();
      if ( (unsigned int)wireguard_process_cookie_message(v26) )
        return 0;
      else
        return 2;
    case 4u:
      peer_keypair_for_idx = get_peer_keypair_for_idx(a1 + 288, *(unsigned int *)(a2 + 4));
      if ( !peer_keypair_for_idx )
        return 2;
      v9 = peer_keypair_for_idx;
      if ( *(_BYTE *)(peer_keypair_for_idx + 96) != 1
        || ((v10 = *(_QWORD *)(peer_keypair_for_idx + 8), v11 = *(_QWORD *)(a1 + 296), *(_BYTE *)(v11 + 212) != 1)
          ? (v15 = 180)
          : ((v13 = *(_DWORD *)(v11 + 252), (v12 = *(unsigned int *)(v11 + 256)) == 0) ? (v14 = v13 == 0) : (v14 = 0),
             !v14 ? (v15 = v12) : (v15 = 180)),
            (wireguard_expired(v10, v15) & 1) != 0 || *(_QWORD *)(v9 + 56) > 0xFFFFFFFFFFFFDFFELL) )
      {
        keypair_destroy(v9);
        return 2;
      }
      v16 = *(_QWORD *)(a2 + 8);
      if ( !(unsigned int)chacha20poly1305_decrypt(a4, a2 + 16, v7 - 16, 0, 0, v16, v9 + 64) )
        return 2;
      if ( *(_BYTE *)(v9 + 1) == 1 )
      {
        v17 = *(_QWORD *)(v9 + 8);
        v18 = *(_QWORD *)(a1 + 296);
        if ( *(_BYTE *)(v18 + 212) == 1 )
        {
          if ( *(_DWORD *)(v18 + 252) || *(_DWORD *)(v18 + 256) )
            v19 = sub_1003AC9CC(v18 + 252);
          else
            v19 = 180;
          v20 = *(unsigned int *)(v18 + 260);
          if ( !*(_QWORD *)(v18 + 260) )
            v20 = 10;
          v21 = *(unsigned int *)(v18 + 244);
          if ( !*(_QWORD *)(v18 + 244) )
            v21 = 5;
          v22 = v21 + v20;
          v23 = v22 >= v19 ? 0LL : v19 - (unsigned int)v22;
        }
        else
        {
          v23 = 165;
        }
        v36 = wireguard_expired(v17, v23);
      }
      else
      {
        v36 = 0;
      }
      if ( (unsigned __int64)(v7 - 16) >= 0x11 && !(unsigned int)wireguard_check_replay(v9, v16) )
        return 2;
      v37 = wireguard_sys_now();
      *(_QWORD *)(v9 + 112) = v37;
      *(_QWORD *)(a1 + 1128) = v37;
      keypair_update(a1 + 288, v9);
      if ( v9 == a1 + 696 )
      {
        *(_BYTE *)(a1 + 1137) = 0;
        *(_DWORD *)(a1 + 1140) = 0;
      }
      if ( v36 )
        *(_BYTE *)(a1 + 1136) = 1;
      v38 = *(_QWORD *)(a1 + 296);
      v39 = *(unsigned __int8 *)(v38 + 212);
      if ( v39 == 1 )
        *(_BYTE *)(a1 + 1182) = 0;
      v40 = v7 - 32;
      v41 = *(unsigned int *)(a1 + 232) + v7;
      if ( v41 >= 0xFFFFFFFF )
        LODWORD(v41) = -1;
      if ( *(_DWORD *)(a1 + 280) < (unsigned int)v41 )
        *(_DWORD *)(a1 + 280) = v41;
      if ( v7 == 32 )
        return 0;
      v42 = *a4;
      if ( !*a4 )
        return 0;
      if ( v39 )
      {
        if ( *(_BYTE *)(a1 + 1180) == 1 )
        {
          *(_BYTE *)(a1 + 1181) = 1;
        }
        else
        {
          *(_QWORD *)(a1 + 1160) = *(_QWORD *)(a1 + 1128);
          if ( *(_DWORD *)(v38 + 260) || *(_DWORD *)(v38 + 264) )
            v45 = sub_1003AC9CC(v38 + 260);
          else
            v45 = 10;
          *(_DWORD *)(a1 + 1176) = v45;
          *(_BYTE *)(a1 + 1180) = 1;
        }
        v42 = *a4;
        if ( !*a4 )
          return 0;
      }
      v46 = v42 >> 4;
      if ( v40 >= 0x14 && v46 == 4 )
      {
        v49 = __rev16(*((unsigned __int16 *)a4 + 1));
        if ( (unsigned int)v49 >= 0x14 && v49 <= v40 )
          goto LABEL_98;
        return 2;
      }
      v48 = v40 >= 0x28 && v46 == 6;
      if ( !v48 || (unsigned __int64)__rev16(*((unsigned __int16 *)a4 + 2)) + 40 > v40 )
        return 2;
LABEL_98:
      if ( (v42 & 0xF0) == 0x40 )
        return 4;
      else
        return 6;
    default:
      return 2;
  }
}
