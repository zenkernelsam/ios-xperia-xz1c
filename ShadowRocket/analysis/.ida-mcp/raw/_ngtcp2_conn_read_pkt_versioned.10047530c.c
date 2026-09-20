// _ngtcp2_conn_read_pkt_versioned @ 0x10047530c
__int64 __fastcall ngtcp2_conn_read_pkt_versioned(
        __int64 a1,
        __int64 *a2,
        __int64 a3,
        __int64 *a4,
        __int64 a5,
        unsigned __int64 a6,
        __int64 a7)
{
  _BYTE *v13; // x21
  __int64 v14; // x20
  __int64 v15; // x0
  int v16; // w0
  int v17; // w0
  int v18; // w0
  int v19; // w0
  int v20; // w0
  int v21; // w0
  __int64 v22; // x0
  _BYTE *v23; // x0
  void (__fastcall *v24)(_QWORD, _QWORD, _BYTE *); // x8
  int v25; // w8
  bool v26; // cf
  unsigned int v27; // w8
  __int64 v28; // x25
  __int64 v29; // x0
  __int64 v30; // x8
  __int64 v31; // x20
  __int64 v32; // x0
  int v33; // w0
  int v34; // w0
  int v35; // w0
  int v36; // w0
  int v37; // w0
  int v38; // w0
  _BYTE *v39; // x0
  void (__fastcall *v40)(_QWORD, _QWORD, _BYTE *); // x8
  int64x2_t *v41; // x21
  unsigned __int64 v42; // x20
  unsigned __int64 v43; // x0
  int64x2_t v44; // q1
  __int64 v45; // x27
  __int64 v46; // x0
  int v47; // w0
  int v48; // w0
  int v49; // w0
  int v50; // w0
  int v51; // w0
  int v52; // w0
  __int64 v53; // x0
  int v54; // w0
  __int64 v55; // x0
  _BYTE *v56; // x0
  void (__fastcall *v57)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v58; // x20
  __int64 v59; // x0
  int v60; // w0
  int v61; // w0
  int v62; // w0
  int v63; // w0
  int v64; // w0
  int v65; // w0
  _BYTE *v66; // x0
  void (__fastcall *v67)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v69; // x20
  __int64 v70; // x0
  int v71; // w0
  int v72; // w0
  int v73; // w0
  int v74; // w0
  int v75; // w0
  int v76; // w0
  _BYTE *v77; // x0
  void (__fastcall *v78)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v79; // x0
  __int64 v80; // [xsp+10h] [xbp-80h]
  _BYTE *v81; // [xsp+18h] [xbp-78h]
  __int64 v82; // [xsp+20h] [xbp-70h]
  __int64 v83; // [xsp+38h] [xbp-58h] BYREF

  v83 = 0;
  if ( (*(_BYTE *)(a1 + 9985) & 0x10) != 0 )
    sub_100528438();
  v13 = (_BYTE *)(a1 + 7225);
  ((void (*)(void))sub_100475A34)();
  if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (v13[1263] & 1) != 0 )
  {
    v14 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
    v15 = ngtcp2_log_timestamp(a1 + 8472);
    v16 = ngtcp2_fmt_write_uint64w(v14, v15, 8);
    v17 = ngtcp2_fmt_write_str(v16, " 0x");
    v18 = ngtcp2_fmt_write_str(v17, (char *)(a1 + 8520));
    v19 = ngtcp2_fmt_write_str(v18, " ");
    v20 = ngtcp2_fmt_write_str(v19, "con");
    v21 = ngtcp2_fmt_write_str(v20, " ");
    v22 = ngtcp2_fmt_write_str(v21, "recv packet len=");
    v23 = (_BYTE *)ngtcp2_fmt_write_uint64(v22, a6);
    *v23 = 0;
    v24 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
    if ( !v24 )
    {
      (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(*(_QWORD *)(a1 + 8512), "%s", *(const char **)(a1 + 8568));
      if ( !a6 )
        return 0;
      goto LABEL_8;
    }
    v24(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v23[-*(_QWORD *)(a1 + 8568)]);
  }
  if ( !a6 )
    return 0;
LABEL_8:
  if ( !*(_DWORD *)(a1 + 9992) && !(unsigned int)ngtcp2_path_eq(a1 + 2336) )
  {
    v30 = *(_QWORD *)(a1 + 8456);
    if ( (!v30 || !(unsigned int)ngtcp2_path_eq(v30 + 56))
      && !(unsigned int)ngtcp2_dcidtr_check_path_retired(a1 + 2496, a2) )
    {
      if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (v13[1263] & 1) != 0 )
      {
        v31 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
        v32 = ngtcp2_log_timestamp(a1 + 8472);
        v33 = ngtcp2_fmt_write_uint64w(v31, v32, 8);
        v34 = ngtcp2_fmt_write_str(v33, " 0x");
        v35 = ngtcp2_fmt_write_str(v34, (char *)(a1 + 8520));
        v36 = ngtcp2_fmt_write_str(v35, " ");
        v37 = ngtcp2_fmt_write_str(v36, "con");
        v38 = ngtcp2_fmt_write_str(v37, " ");
        v39 = (_BYTE *)ngtcp2_fmt_write_str(v38, "ignore packet from unknown path");
        *v39 = 0;
        v40 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
        if ( v40 )
          v40(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v39[-*(_QWORD *)(a1 + 8568)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
            *(_QWORD *)(a1 + 8512),
            "%s",
            *(const char **)(a1 + 8568));
      }
      goto LABEL_85;
    }
  }
  if ( !a4 )
    a4 = &v83;
  v25 = *(_DWORD *)(a1 + 192);
  if ( v25 > 3 )
  {
    switch ( v25 )
    {
      case 4:
        v28 = sub_100475EB0(a1, a7);
        if ( (_DWORD)v28 )
          return v28;
        goto LABEL_42;
      case 5:
        return 4294967073LL;
      case 6:
        return 4294967072LL;
    }
  }
  else
  {
    v26 = (unsigned int)v25 >= 2;
    v27 = v25 - 2;
    if ( !v26 )
    {
      v29 = sub_100475A6C(a1, a2, a4, a5, a6, a7);
      if ( (v29 & 0x8000000000000000LL) == 0 )
      {
        a6 -= v29;
        if ( !a6 )
          return 0;
        if ( !*(_QWORD *)(a1 + 976) )
          sub_1005284B0();
LABEL_28:
        a5 += v29;
LABEL_42:
        if ( (unsigned int)ngtcp2_path_eq(a1 + 2336) )
          *(_QWORD *)(a1 + 2456) += a6;
        if ( !*(_DWORD *)(a1 + 9992)
          || !*v13
          || (unsigned int)ngtcp2_addr_eq((__int64 *)(a1 + 2336), a2)
          || (unsigned int)sub_100484CD4(a1, a2) )
        {
          v80 = a5;
          v81 = v13;
          v41 = (int64x2_t *)(v13 + 1183);
          v82 = vdupq_n_s64(1u).u64[0];
          v42 = a6;
          while ( 1 )
          {
            v43 = sub_100480500(a1, a2, a4, a5, v42, a6, a7, a7);
            v28 = v43;
            if ( (v43 & 0x8000000000000000LL) != 0 )
              break;
            v26 = v42 >= v43;
            v42 -= v43;
            if ( !v26 )
              sub_100528488();
            v44.i64[0] = v82;
            v44.i64[1] = v43;
            *v41 = vaddq_s64(*v41, v44);
            if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (v81[1263] & 2) != 0 )
            {
              v45 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
              v46 = ngtcp2_log_timestamp(a1 + 8472);
              v47 = ngtcp2_fmt_write_uint64w(v45, v46, 8);
              v48 = ngtcp2_fmt_write_str(v47, " 0x");
              v49 = ngtcp2_fmt_write_str(v48, (char *)(a1 + 8520));
              v50 = ngtcp2_fmt_write_str(v49, " ");
              v51 = ngtcp2_fmt_write_str(v50, "pkt");
              v52 = ngtcp2_fmt_write_str(v51, " ");
              v53 = ngtcp2_fmt_write_str(v52, "read packet ");
              v54 = ngtcp2_fmt_write_int64(v53, v28);
              v55 = ngtcp2_fmt_write_str(v54, " left ");
              v56 = (_BYTE *)ngtcp2_fmt_write_uint64(v55, v42);
              *v56 = 0;
              v57 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
              if ( v57 )
                v57(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v56[-*(_QWORD *)(a1 + 8568)]);
              else
                (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
                  *(_QWORD *)(a1 + 8512),
                  "%s",
                  *(const char **)(a1 + 8568));
            }
            a5 += v28;
            if ( !v42 )
              return 0;
          }
          if ( (unsigned int)ngtcp2_err_is_fatal(v43) )
            return v28;
          if ( v28 != -224 && (a5 != v80 || (unsigned int)sub_100485138(a1, a2)) )
          {
            if ( v28 == -226 )
            {
LABEL_85:
              v28 = 0;
              ++*(_QWORD *)(a1 + 8448);
            }
            return v28;
          }
          return 4294967072LL;
        }
        if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (v13[1263] & 2) != 0 )
        {
          v69 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
          v70 = ngtcp2_log_timestamp(a1 + 8472);
          v71 = ngtcp2_fmt_write_uint64w(v69, v70, 8);
          v72 = ngtcp2_fmt_write_str(v71, " 0x");
          v73 = ngtcp2_fmt_write_str(v72, (char *)(a1 + 8520));
          v74 = ngtcp2_fmt_write_str(v73, " ");
          v75 = ngtcp2_fmt_write_str(v74, "pkt");
          v76 = ngtcp2_fmt_write_str(v75, " ");
          v77 = (_BYTE *)ngtcp2_fmt_write_str(v76, "packet is discarded because active migration is disabled");
          *v77 = 0;
          v78 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
          if ( v78 )
            v78(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v77[-*(_QWORD *)(a1 + 8568)]);
          else
            (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
              *(_QWORD *)(a1 + 8512),
              "%s",
              *(const char **)(a1 + 8568));
        }
        return 0;
      }
      return v29;
    }
    if ( v27 < 2 )
    {
      if ( !(unsigned int)ngtcp2_path_eq(a1 + 2336) )
      {
        if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (v13[1263] & 1) != 0 )
        {
          v58 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
          v59 = ngtcp2_log_timestamp(a1 + 8472);
          v60 = ngtcp2_fmt_write_uint64w(v58, v59, 8);
          v61 = ngtcp2_fmt_write_str(v60, " 0x");
          v62 = ngtcp2_fmt_write_str(v61, (char *)(a1 + 8520));
          v63 = ngtcp2_fmt_write_str(v62, " ");
          v64 = ngtcp2_fmt_write_str(v63, "con");
          v65 = ngtcp2_fmt_write_str(v64, " ");
          v66 = (_BYTE *)ngtcp2_fmt_write_str(v65, "ignore packet from unknown path during handshake");
          *v66 = 0;
          v67 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
          if ( v67 )
            v67(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v66[-*(_QWORD *)(a1 + 8568)]);
          else
            (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
              *(_QWORD *)(a1 + 8512),
              "%s",
              *(const char **)(a1 + 8568));
        }
        if ( *(_DWORD *)(a1 + 192) == 2
          && !ngtcp2_strm_rx_offset(*(_QWORD *)(a1 + 704) + 272LL)
          && (!*(_QWORD *)(*(_QWORD *)(a1 + 704) + 384LL) || !(unsigned int)ngtcp2_rob_data_buffered()) )
        {
          return 4294967064LL;
        }
        return 0;
      }
      v29 = sub_100475A6C(a1, a2, a4, a5, a6, a7);
      if ( (v29 & 0x8000000000000000LL) == 0 )
      {
        a6 -= v29;
        if ( !a6 )
          return 0;
        if ( !*(_QWORD *)(a1 + 976) )
          sub_100528460();
        goto LABEL_28;
      }
      return v29;
    }
  }
  v79 = ngtcp2_unreachable_fail("ngtcp2_conn.c", 10441, "ngtcp2_conn_read_pkt_versioned");
  return sub_100475A34(v79);
}
