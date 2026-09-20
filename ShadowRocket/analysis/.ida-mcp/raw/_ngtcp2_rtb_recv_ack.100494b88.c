// _ngtcp2_rtb_recv_ack @ 0x100494b88
__int64 __fastcall ngtcp2_rtb_recv_ack(
        __int64 a1,
        unsigned __int64 *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v7; // x28
  unsigned __int64 *v11; // x27
  signed __int64 v13; // x8
  __int64 v14; // x20
  int v15; // w9
  __int64 v16; // x8
  __int64 v17; // x22
  __int64 v18; // x20
  unsigned __int64 v19; // x0
  __int64 v20; // x0
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x0
  __int64 v24; // x0
  __int64 v25; // x0
  _BYTE *v26; // x0
  __int64 v27; // x8
  __int64 v28; // x22
  __int64 v29; // x8
  __int64 updated; // x0
  __int64 v31; // x1
  __int64 v32; // x8
  int v33; // w20
  signed __int64 v34; // x22
  signed __int64 v35; // x8
  __int64 v36; // x3
  __int16 v37; // w9
  __int64 v38; // x23
  unsigned __int64 *v39; // x26
  _QWORD *v40; // x8
  __int64 v41; // x22
  __int64 v42; // x27
  __int64 v43; // x1
  __int64 v44; // x8
  __int16 v45; // w8
  __int64 v46; // x26
  __int64 *v47; // x27
  __int64 *v48; // x20
  __int64 v49; // x21
  void (__fastcall *v50)(__int64, __int64, _QWORD *, __int64); // x8
  unsigned __int64 v52; // x1
  __int64 v53; // x23
  __int64 v54; // x8
  unsigned __int64 v55; // x10
  __int64 v56; // x9
  unsigned __int64 v57; // x8
  __int64 *v58; // x23
  __int64 v59; // x8
  int v60; // w9
  __int64 v61; // x8
  __int64 v62; // x22
  int v63; // w8
  __int64 acked_offset; // x20
  __int64 v65; // x28
  __int64 v66; // x0
  _QWORD *v67; // x0
  __int64 v68; // x1
  __int64 (__fastcall *v69)(__int64, __int64, _QWORD); // x8
  __int64 v70; // x20
  __int64 v71; // x22
  __int64 v72; // x0
  unsigned __int64 v73; // x20
  _QWORD *v74; // x1
  __int64 v75; // x8
  unsigned __int64 v76; // x22
  __int64 v77; // x8
  unsigned __int64 v78; // x8
  __int64 *v79; // x20
  __int64 v80; // x22
  __int64 *v81; // x20
  __int64 v82; // x22
  void (__fastcall *v83)(__int64, __int64, __int64); // x8
  bool v84; // zf
  int v85; // w0
  void (__fastcall *v86)(__int64, __int64, _QWORD *, __int64); // x8
  unsigned __int64 *v88; // [xsp+8h] [xbp-E8h]
  __int64 v89; // [xsp+10h] [xbp-E0h]
  __int64 v90; // [xsp+18h] [xbp-D8h]
  __int64 v91; // [xsp+20h] [xbp-D0h]
  __int64 v92; // [xsp+28h] [xbp-C8h]
  __int64 v94; // [xsp+30h] [xbp-C0h]
  __int64 v95; // [xsp+38h] [xbp-B8h]
  __int64 v96; // [xsp+40h] [xbp-B0h]
  __int64 v97; // [xsp+48h] [xbp-A8h]
  _QWORD v98[2]; // [xsp+50h] [xbp-A0h] BYREF
  unsigned __int64 v99; // [xsp+60h] [xbp-90h]
  __int64 v100; // [xsp+68h] [xbp-88h]
  __int64 v101; // [xsp+70h] [xbp-80h]
  __int64 *v102; // [xsp+78h] [xbp-78h] BYREF
  __int64 v103; // [xsp+80h] [xbp-70h] BYREF
  __int64 v104; // [xsp+88h] [xbp-68h]
  _QWORD v105[2]; // [xsp+90h] [xbp-60h] BYREF

  v7 = a7;
  v11 = a2;
  v13 = a2[1];
  v105[0] = v13;
  v14 = *(_QWORD *)(a1 + 152);
  v98[0] = 0;
  v98[1] = 0;
  v99 = 0;
  v100 = -1;
  v101 = -1;
  v102 = 0;
  v96 = *(_QWORD *)(a1 + 240);
  v95 = *(_QWORD *)(a1 + 248);
  if ( a4 )
  {
    v15 = *(_DWORD *)(a4 + 9984);
    if ( (~v15 & 0x10800) == 0 && v13 >= *(_QWORD *)(*(_QWORD *)(a4 + 952) + 40LL) )
    {
      *(_DWORD *)(a4 + 9984) = v15 & 0xFFFEF7FF;
      *(_QWORD *)(a4 + 7656) = a7;
      v16 = *(_QWORD *)(a1 + 160);
      if ( (*(_QWORD *)v16 || *(_QWORD *)(v16 + 8)) && (*(_BYTE *)(v16 + 16) & 0x10) != 0 )
      {
        v17 = v14;
        v18 = ngtcp2_fmt_write_str(*(_QWORD *)(v16 + 96), "I");
        v19 = ngtcp2_log_timestamp(*(_QWORD *)(a1 + 160));
        v20 = ngtcp2_fmt_write_uint64w(v18, v19, 8u);
        v21 = ngtcp2_fmt_write_str(v20, " 0x");
        v22 = ngtcp2_fmt_write_str(v21, (char *)(*(_QWORD *)(a1 + 160) + 48LL));
        v23 = ngtcp2_fmt_write_str(v22, " ");
        v24 = ngtcp2_fmt_write_str(v23, "cry");
        v25 = ngtcp2_fmt_write_str(v24, " ");
        v26 = (_BYTE *)ngtcp2_fmt_write_str(v25, "key update confirmed");
        *v26 = 0;
        v27 = *(_QWORD *)(a1 + 160);
        if ( *(_QWORD *)v27 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v27)(
            *(_QWORD *)(v27 + 40),
            *(_QWORD *)(v27 + 96),
            &v26[-*(_QWORD *)(v27 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v27 + 8))(*(_QWORD *)(v27 + 40), "%s", *(const char **)(v27 + 96));
        v14 = v17;
      }
    }
  }
  v28 = *(_QWORD *)(a1 + 184);
  v29 = v105[0];
  if ( v28 < v105[0] )
    *(_QWORD *)(a1 + 184) = v105[0];
  v97 = v29;
  ngtcp2_rst_reset_rate_sample(*(_QWORD **)(a1 + 144), a3);
  updated = ngtcp2_ksl_lower_bound(a1 + 16, (__int64)v105);
  v103 = updated;
  v104 = v31;
  v32 = *(unsigned int *)(updated + 280);
  if ( v31 == v32 && !*(_QWORD *)updated )
  {
    if ( a4 && v28 < v97 )
      sub_1004953F8(a4, a5, *(_QWORD *)(a1 + 152), a3, v11, 0, v98, v7);
    v50 = *(void (__fastcall **)(__int64, __int64, _QWORD *, __int64))(v14 + 48);
    if ( v50 )
      v50(v14, a3, v98, v7);
    return 0;
  }
  v91 = v28;
  v92 = v14;
  v33 = 0;
  v34 = v105[0] - v11[7];
  while ( v31 != v32 || *(_QWORD *)updated )
  {
    v35 = *(_QWORD *)(*(_QWORD *)(updated + 272) + v31 * *(unsigned __int16 *)(updated + 284));
    if ( v35 > v105[0] )
      sub_10052B818();
    if ( v35 < v34 )
      break;
    v36 = *(_QWORD *)(updated + 8 * v31 + 16);
    v37 = *(_WORD *)(v36 + 112);
    if ( (v37 & 0x200) != 0 )
    {
LABEL_40:
      v46 = -203;
      v47 = v102;
      if ( !v102 )
        return v46;
      goto LABEL_41;
    }
    if ( *(_QWORD *)(a1 + 184) == v35 )
      v100 = *(_QWORD *)(v36 + 32);
    if ( (v37 & 4) != 0 )
      v33 = 1;
    sub_1004956D8(a1, &v103, &v102);
    updated = v103;
    v31 = v104;
    v32 = *(unsigned int *)(v103 + 280);
  }
  if ( v11[8] )
  {
    v38 = 0;
    while ( 1 )
    {
      v39 = v11;
      v40 = (_QWORD *)(v11[9] + 16 * v38);
      v41 = v34 - *v40 - 2;
      v105[0] = v41;
      v42 = v40[1];
      updated = ngtcp2_ksl_lower_bound(a1 + 16, (__int64)v105);
      v103 = updated;
      v104 = v43;
      v44 = *(unsigned int *)(updated + 280);
      if ( v43 == v44 && !*(_QWORD *)updated )
        break;
      v34 = v41 - v42;
      v11 = v39;
      while ( (v43 != v44 || *(_QWORD *)updated)
           && *(_QWORD *)(*(_QWORD *)(updated + 272) + v43 * *(unsigned __int16 *)(updated + 284)) >= v34 )
      {
        v45 = *(_WORD *)(*(_QWORD *)(updated + 8 * v43 + 16) + 112LL);
        if ( (v45 & 0x200) != 0 )
          goto LABEL_40;
        if ( (v45 & 4) != 0 )
          v33 = 1;
        sub_1004956D8(a1, &v103, &v102);
        updated = v103;
        v43 = v104;
        v44 = *(unsigned int *)(v103 + 280);
      }
      if ( ++v38 >= v39[8] )
        goto LABEL_50;
    }
    v11 = v39;
  }
LABEL_50:
  if ( v100 != -1 && v33 != 0 )
  {
    if ( (unsigned __int64)(a6 - v100) <= 1 )
      v52 = 1;
    else
      v52 = a6 - v100;
    v101 = v52;
    updated = ngtcp2_conn_update_rtt(a4, v52, v11[3], v7);
  }
  v88 = v11;
  v47 = v102;
  if ( !a4 )
  {
    if ( v102 )
    {
      v46 = 0;
      do
      {
        sub_100495748(a1, v47, a3, a5, v7);
        v81 = (__int64 *)*v47;
        ++v46;
        v82 = *(_QWORD *)(a1 + 8);
        ngtcp2_frame_chain_list_objalloc_del((_QWORD *)v47[3], *(_QWORD *)a1, *(_QWORD *)(a1 + 176));
        v47[3] = 0;
        ngtcp2_opl_push((_QWORD *)(v82 + 56), v47);
        v47 = v81;
      }
      while ( v81 );
      v53 = 0;
      goto LABEL_119;
    }
LABEL_118:
    v53 = 0;
    v46 = 0;
LABEL_119:
    v83 = *(void (__fastcall **)(__int64, __int64, __int64))(*(_QWORD *)(a1 + 152) + 32LL);
    if ( v83 )
      v84 = v96 == v95;
    else
      v84 = 1;
    if ( !v84 && *(_QWORD *)(a1 + 240) == *(_QWORD *)(a1 + 248) )
      v83(v92, a3, v7);
    if ( v46 )
    {
      ngtcp2_rst_on_ack_recv(*(unsigned __int64 **)(a1 + 144), a3);
      if ( !a4 )
      {
LABEL_132:
        v86 = *(void (__fastcall **)(__int64, __int64, _QWORD *, __int64))(v92 + 48);
        if ( v86 )
          v86(v92, a3, v98, v7);
        return v46;
      }
      v85 = sub_1004957FC(a1, v98, a4, a5, a3, v7);
      if ( v85 )
        return v85;
    }
    if ( a4 && v91 < v97 )
      sub_1004953F8(a4, a5, *(_QWORD *)(a1 + 152), a3, v88, v53, v98, v7);
    goto LABEL_132;
  }
  if ( !v102 )
    goto LABEL_118;
  v46 = 0;
  v53 = 0;
  v89 = v7;
  while ( 1 )
  {
    v54 = v47[1];
    v55 = *((unsigned __int16 *)v47 + 56);
    if ( v54 >= *(_QWORD *)(a5 + 48) )
      v56 = (v55 >> 5) & 1;
    else
      v56 = 0;
    v90 = v56;
    if ( (v55 & 0x80) != 0 )
    {
      updated = *(_QWORD *)(a4 + 8464);
      if ( updated )
      {
        if ( *(_QWORD *)(updated + 32) <= v54 )
        {
          ngtcp2_pmtud_probe_success((_QWORD *)updated, v47[6]);
          v57 = v47[6];
          if ( *(_QWORD *)(a4 + 2464) < v57 )
          {
            *(_QWORD *)(a4 + 2464) = v57;
            *(_QWORD *)(a4 + 8360) = ngtcp2_conn_get_path_max_tx_udp_payload_size2(a4);
          }
          updated = ngtcp2_pmtud_finished(*(_QWORD *)(a4 + 8464));
          if ( (_DWORD)updated )
            updated = ngtcp2_conn_stop_pmtud(a4);
        }
      }
    }
    v94 = v53;
    v58 = (__int64 *)v47[3];
    if ( v58 )
      break;
LABEL_109:
    if ( v47[1] >= *(_QWORD *)(a1 + 224) )
    {
      v78 = v47[7];
      if ( v99 > v78 )
        sub_10052B890(updated);
      v98[0] += v47[6];
      v99 = v78;
      sub_100495748(a1, v47, a3, a5, v7);
      ++v46;
    }
    v53 = v94 + v90;
    v79 = (__int64 *)*v47;
    v80 = *(_QWORD *)(a1 + 8);
    ngtcp2_frame_chain_list_objalloc_del((_QWORD *)v47[3], *(_QWORD *)a1, *(_QWORD *)(a1 + 176));
    v47[3] = 0;
    updated = (__int64)ngtcp2_opl_push((_QWORD *)(v80 + 56), v47);
    v47 = v79;
    if ( !v79 )
      goto LABEL_119;
  }
  while ( 1 )
  {
    v59 = v58[1];
    if ( v59 )
    {
      v60 = *(_DWORD *)(v59 + 8);
      if ( (v60 & 1) != 0 )
        goto LABEL_108;
      *(_DWORD *)(v59 + 8) = v60 | 1;
    }
    v61 = v58[3];
    if ( v61 > 23 )
      break;
    if ( v61 == 4 )
    {
      updated = ngtcp2_conn_find_stream(a4);
      if ( !updated )
        goto LABEL_108;
      v68 = updated;
      *(_DWORD *)(updated + 200) |= 0x20u;
      v67 = (_QWORD *)a4;
      goto LABEL_97;
    }
    if ( v61 != 6 )
    {
      if ( v61 != 8 )
        goto LABEL_108;
      updated = ngtcp2_conn_find_stream(a4);
      if ( !updated )
        goto LABEL_108;
      v62 = updated;
      v63 = *(_DWORD *)(updated + 200);
      *(_DWORD *)(updated + 200) = v63 | 0x80;
      if ( *((_DWORD *)v58 + 9) )
        *(_DWORD *)(updated + 200) = v63 | 0xC0;
      acked_offset = ngtcp2_strm_get_acked_offset(updated);
      v65 = v58[6];
      v66 = ngtcp2_vec_len(v58[8], v58[7]);
      LODWORD(updated) = ngtcp2_strm_ack_data(v62, v65, v66);
      if ( (_DWORD)updated )
        goto LABEL_135;
      v7 = v89;
      if ( *(_QWORD *)(a4 + 272) )
      {
        updated = ngtcp2_strm_get_acked_offset(v62);
        if ( updated == acked_offset && !*((_DWORD *)v58 + 9) )
          goto LABEL_108;
        if ( (*(unsigned int (__fastcall **)(__int64, _QWORD, __int64, __int64, _QWORD, _QWORD))(a4 + 272))(
               a4,
               *(_QWORD *)(v62 + 176),
               acked_offset,
               updated - acked_offset,
               *(_QWORD *)(a4 + 9968),
               *(_QWORD *)(v62 + 184)) )
        {
          goto LABEL_134;
        }
      }
      v67 = (_QWORD *)a4;
      v68 = v62;
LABEL_97:
      updated = ngtcp2_conn_close_stream_if_shut_rdwr(v67, v68);
      if ( (_DWORD)updated )
        goto LABEL_135;
      goto LABEL_108;
    }
    v70 = ngtcp2_strm_get_acked_offset(a5 + 272);
    v71 = v58[6];
    v72 = ngtcp2_vec_len(v58[8], v58[7]);
    LODWORD(updated) = ngtcp2_strm_ack_data(a5 + 272, v71, v72);
    if ( (_DWORD)updated )
      goto LABEL_135;
    updated = ngtcp2_strm_get_acked_offset(a5 + 272);
    v73 = updated - v70;
    if ( v73 )
    {
      while ( 1 )
      {
        v74 = *(_QWORD **)(a5 + 248);
        if ( !v74 )
          sub_10052B868();
        v75 = v74[3];
        v76 = v74[4] - v75;
        if ( v73 < v76 )
          break;
        *(_QWORD *)(a5 + 248) = *v74;
        updated = ngtcp2_mem_free(*(_QWORD *)(a4 + 9920), (__int64)v74);
        v73 -= v76;
        if ( !v73 )
          goto LABEL_108;
      }
      v74[3] = v75 + v73;
    }
LABEL_108:
    v58 = (__int64 *)*v58;
    if ( !v58 )
      goto LABEL_109;
  }
  if ( (unsigned __int64)(v61 - 48) >= 2 )
  {
    if ( v61 == 24 )
    {
      v77 = *(_QWORD *)(a4 + 5904);
      if ( !v77 )
        sub_10052B840(updated);
      *(_QWORD *)(a4 + 5904) = v77 - 1;
    }
    else if ( v61 == 25 )
    {
      updated = ngtcp2_dcidtr_untrack_retired_seq(a4 + 2496, v58[4]);
    }
    goto LABEL_108;
  }
  v69 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a4 + 456);
  if ( !v69 )
    goto LABEL_108;
  updated = v69(a4, v58[4], *(_QWORD *)(a4 + 9968));
  if ( !(_DWORD)updated )
    goto LABEL_108;
LABEL_134:
  LODWORD(updated) = -502;
LABEL_135:
  v102 = v47;
  v46 = (int)updated;
  if ( v47 )
  {
    do
    {
LABEL_41:
      v48 = (__int64 *)*v47;
      v49 = *(_QWORD *)(a1 + 8);
      ngtcp2_frame_chain_list_objalloc_del((_QWORD *)v47[3], *(_QWORD *)a1, *(_QWORD *)(a1 + 176));
      v47[3] = 0;
      ngtcp2_opl_push((_QWORD *)(v49 + 56), v47);
      v47 = v48;
    }
    while ( v48 );
  }
  return v46;
}
