// _ngtcp2_conn_write_single_frame_pkt @ 0x1004743a8
__int64 __fastcall ngtcp2_conn_write_single_frame_pkt(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        char a6,
        __int64 a7,
        _QWORD *a8,
        unsigned __int16 a9,
        __int64 a10,
        __int64 a11)
{
  _QWORD *v11; // x24
  __int64 v14; // x25
  __int64 v16; // x27
  __int64 v17; // x20
  __int64 v18; // x8
  __int64 v19; // x23
  int v20; // w9
  __int64 v21; // x22
  __int64 *v22; // x8
  __int64 v23; // x8
  __int64 v24; // x8
  _QWORD *v25; // x25
  int v26; // w23
  char v27; // w24
  __int64 v28; // x9
  int v29; // w0
  __int64 v30; // x27
  __int64 v31; // x4
  __int64 v32; // x9
  int v33; // w0
  int v34; // w0
  int v35; // w23
  __int64 v37; // x0
  __int64 v38; // x5
  __int64 v39; // x21
  __int64 v40; // x25
  __int64 v41; // x26
  int64x2_t v42; // q1
  __int64 v43; // x26
  int v44; // w0
  int v45; // w0
  int v46; // w21
  int v47; // w8
  __int64 v48; // x21
  __int64 v49; // x0
  int v50; // w0
  int v51; // w0
  int v52; // w0
  int v53; // w0
  int v54; // w0
  int v55; // w0
  __int64 v56; // x0
  _BYTE *v57; // x0
  void (__fastcall *v58)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v59; // x0
  __int64 v60; // x1
  __int64 v61; // x2
  __int64 v63; // [xsp+10h] [xbp-200h]
  unsigned int v64; // [xsp+18h] [xbp-1F8h]
  __int64 v67; // [xsp+28h] [xbp-1E8h] BYREF
  __int128 v68; // [xsp+30h] [xbp-1E0h] BYREF
  __int64 v69; // [xsp+40h] [xbp-1D0h]
  __int64 v70; // [xsp+48h] [xbp-1C8h]
  __int64 v71; // [xsp+50h] [xbp-1C0h]
  __int64 v72; // [xsp+58h] [xbp-1B8h]
  __int64 v73; // [xsp+68h] [xbp-1A8h]
  __int64 v74; // [xsp+78h] [xbp-198h] BYREF
  __int64 v75; // [xsp+80h] [xbp-190h]
  _BYTE v76[64]; // [xsp+C8h] [xbp-148h] BYREF
  __int64 v77; // [xsp+108h] [xbp-108h]
  _BYTE v78[120]; // [xsp+138h] [xbp-D8h] BYREF

  v11 = a8;
  v14 = a2;
  v16 = a11;
  v64 = a9;
  if ( (_DWORD)a5 == 64 )
  {
    v17 = a1 + 720;
    v24 = *(_QWORD *)(a1 + 7312);
    if ( v24 && *(_BYTE *)(v24 + 310) && (*(_BYTE *)(a1 + 9985) & 4) != 0 )
    {
      v21 = a3;
      v25 = a8;
      v26 = 2;
    }
    else
    {
      v21 = a3;
      v25 = a8;
      v26 = 0;
    }
    v27 = *(_BYTE *)(*(_QWORD *)(a1 + 952) + 56LL);
    v28 = *(_QWORD *)(a1 + 960);
    v70 = *(_QWORD *)(a1 + 952);
    v71 = v28;
    v29 = sub_100474A84(a1, a1 + 720, a11);
    if ( v29 )
      return v29;
    v63 = v16;
    v31 = 0;
    v19 = v26 & 0xFFFFFFFB | (4 * (v27 & 1));
    v11 = v25;
    v14 = a2;
LABEL_26:
    v68 = *(_OWORD *)(v17 + 480);
    v32 = *(_QWORD *)(a1 + 240);
    v69 = *(_QWORD *)(v17 + 504);
    v72 = v32;
    v73 = *(_QWORD *)(a1 + 256);
    ngtcp2_pkt_hd_init(v76, v19, a5, a7, v31);
    ngtcp2_ppe_init(v78, v21, a4, 0, &v68);
    v33 = ngtcp2_ppe_encode_hd(v78, v76);
    if ( v33 )
    {
      if ( v33 != -202 )
        sub_100528258();
    }
    else
    {
      ngtcp2_log_tx_pkt_hd(a1 + 8472, v76);
      ngtcp2_qlog_pkt_sent_start(a1 + 8576);
      v34 = sub_10047E07C(a1, v78, 0, v76, v11);
      if ( !v34 )
      {
        v74 = 0;
        if ( (a6 & 4) != 0 )
        {
          v37 = ngtcp2_ppe_dgram_padding_size(v78, a4);
          goto LABEL_46;
        }
        if ( (a6 & 1) == 0 )
        {
          if ( (*v11 & 0xFFFFFFFFFFFFFFFELL) != 0x1A )
          {
            v37 = ngtcp2_ppe_padding_size(v78, *(_QWORD *)(a1 + 608) + 22LL);
LABEL_46:
            v75 = v37;
            if ( v37 )
            {
              ngtcp2_log_tx_fr(a1 + 8472, v76, &v74);
              ngtcp2_qlog_write_frame(a1 + 8576, &v74);
              v35 = 1;
            }
            else
            {
              v35 = 0;
            }
            goto LABEL_49;
          }
          if ( a4 <= 0x4AF && *(_DWORD *)(a1 + 9992) )
          {
            v35 = 0;
            v75 = 0;
LABEL_49:
            v30 = ngtcp2_ppe_final(v78, 0);
            if ( v30 < 0 )
              return v30;
            if ( (_DWORD)a5 == 64 )
              ++*(_QWORD *)(v70 + 48);
            ngtcp2_qlog_pkt_sent_end(a1 + 8576, v76, v30);
            if ( (unsigned __int64)(*v11 - 28LL) < 2 )
            {
              v39 = v14;
              v35 = 0;
              v38 = v64;
            }
            else
            {
              v38 = v64;
              if ( (unsigned __int64)(*v11 - 2LL) > 1 )
              {
                v39 = v14;
              }
              else
              {
                ngtcp2_acktr_commit_ack(v17 + 528);
                ngtcp2_acktr_add_ack(v17 + 528, v77, v11[1]);
                if ( (_DWORD)a5 == 64 )
                  sub_100474BD4(a1, v11[1], v63);
                v39 = v14;
                if ( (a6 & 5) == 0 )
                  v35 = 0;
                v38 = a9;
              }
            }
            v40 = a10;
            v41 = a1 + 0x2000;
            if ( !v35 && (v38 & 4) == 0
              || a10 && (v43 = v38, v44 = ngtcp2_path_eq(a1 + 2336), v38 = v43, v41 = a1 + 0x2000, !v44) )
            {
              if ( v39 && *(_DWORD *)(a1 + 6000) == 3 )
                sub_100474D10(a1, v39, 0, v17, v76, v63);
              goto LABEL_66;
            }
            if ( v39 && (*(_DWORD *)(a1 + 6000) == 3 || (v38 & 0x80) == 0) )
            {
              sub_100474D10(a1, v39, &a9, v17, v76, v63);
              v38 = a9;
            }
            v29 = ngtcp2_rtb_entry_objalloc_new(&v67, v76, 0, v63, v30, v38, a1 + 64);
            if ( !v29 )
            {
              v45 = sub_100474E78(a1, v17, v67);
              if ( v45 )
              {
                v46 = v45;
                ngtcp2_rtb_entry_objalloc_del(v67, a1 + 64, a1, *(_QWORD *)(a1 + 9920));
                return v46;
              }
              if ( (a9 & 4) != 0 )
              {
                v47 = *(_DWORD *)(a1 + 9984);
                if ( (v47 & 0x2000) != 0 )
                {
                  *(_QWORD *)(a1 + 9928) = v63;
                  *(_DWORD *)(a1 + 9984) = v47 & 0xFFFFDFFF;
                }
                if ( v40 && *(_QWORD *)(v17 + 1528) )
                {
                  if ( (unsigned int)ngtcp2_path_eq(a1 + 2336) )
                  {
                    --*(_QWORD *)(v17 + 1528);
                    if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(v41 + 296) & 1) != 0 )
                    {
                      v48 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
                      v49 = ngtcp2_log_timestamp(a1 + 8472);
                      v50 = ngtcp2_fmt_write_uint64w(v48, v49, 8);
                      v51 = ngtcp2_fmt_write_str(v50, " 0x");
                      v52 = ngtcp2_fmt_write_str(v51, (char *)(a1 + 8520));
                      v53 = ngtcp2_fmt_write_str(v52, " ");
                      v54 = ngtcp2_fmt_write_str(v53, "con");
                      v55 = ngtcp2_fmt_write_str(v54, " ");
                      v56 = ngtcp2_fmt_write_str(v55, "probe pkt size=");
                      v57 = (_BYTE *)ngtcp2_fmt_write_int64(v56, v30);
                      *v57 = 0;
                      v58 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
                      if ( v58 )
                        v58(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v57[-*(_QWORD *)(a1 + 8568)]);
                      else
                        (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
                          *(_QWORD *)(a1 + 8512),
                          "%s",
                          *(const char **)(a1 + 8568));
                    }
                  }
                  goto LABEL_67;
                }
              }
LABEL_66:
              if ( !v40 )
              {
LABEL_69:
                if ( v35 || (*v11 & 0xFFFFFFFFFFFFFFFELL) != 2 )
                  *(_QWORD *)(a1 + 6008) += v30;
                v42.i64[0] = vdupq_n_s64(1u).u64[0];
                v42.i64[1] = v30;
                *(int64x2_t *)(v41 + 200) = vaddq_s64(*(int64x2_t *)(v41 + 200), v42);
                ngtcp2_qlog_metrics_updated(a1 + 8576, a1 + 8216);
                ++*(_QWORD *)v17;
                return v30;
              }
LABEL_67:
              if ( (unsigned int)ngtcp2_path_eq(a1 + 2336) )
              {
                *(_QWORD *)(a1 + 8072) = v63;
                *(_DWORD *)(a1 + 9984) &= ~0x40u;
              }
              goto LABEL_69;
            }
            return v29;
          }
        }
        v37 = sub_100474BB0(a1, v78);
        goto LABEL_46;
      }
      if ( v34 != -202 )
        sub_100528230();
    }
    return 0;
  }
  v63 = a11;
  if ( (_DWORD)a5 == 18 )
  {
    v17 = *(_QWORD *)(a1 + 712);
    v23 = *(_QWORD *)(a1 + 7312);
    if ( v23 && *(_BYTE *)(v23 + 310) && (*(_BYTE *)(a1 + 9985) & 4) != 0 )
      v19 = 3;
    else
      v19 = 1;
    v21 = a3;
    goto LABEL_24;
  }
  if ( (_DWORD)a5 == 16 )
  {
    v17 = *(_QWORD *)(a1 + 704);
    v18 = *(_QWORD *)(a1 + 7312);
    if ( v18 && *(_BYTE *)(v18 + 310) && (*(_BYTE *)(a1 + 9985) & 4) != 0 )
      v19 = 3;
    else
      v19 = 1;
    v20 = *(_DWORD *)(a1 + 9980);
    if ( v20 && v20 != *(_DWORD *)(a1 + 9976) )
    {
      if ( v20 != *(_DWORD *)(a1 + 8120) )
        sub_100528208();
      v21 = a3;
      v70 = *(_QWORD *)(a1 + 8104);
      v22 = (__int64 *)(a1 + 8112);
      goto LABEL_25;
    }
    v21 = a3;
LABEL_24:
    v70 = *(_QWORD *)(v17 + 232);
    v22 = (__int64 *)(v17 + 240);
LABEL_25:
    v31 = a1 + 608;
    v71 = *v22;
    goto LABEL_26;
  }
  v59 = ngtcp2_unreachable_fail("ngtcp2_conn.c", 4692, "ngtcp2_conn_write_single_frame_pkt");
  return sub_100474A84(v59, v60, v61);
}
