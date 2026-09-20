// _ngtcp2_conn_set_loss_detection_timer @ 0x10047cff8
double __fastcall ngtcp2_conn_set_loss_detection_timer(__int64 a1, unsigned __int64 a2)
{
  __int64 v3; // x13
  __int64 v4; // x21
  __int64 v5; // x8
  __int64 v6; // x9
  unsigned __int64 v7; // x11
  bool v8; // w15
  char v9; // w16
  char v10; // w14
  unsigned __int64 v11; // x13
  __int64 v12; // x20
  __int64 v13; // x0
  int v14; // w0
  int v15; // w0
  int v16; // w0
  int v17; // w0
  int v18; // w0
  int v19; // w0
  __int64 v20; // x0
  int v21; // w0
  _BYTE *v22; // x0
  __int64 v23; // x20
  __int64 v24; // x0
  int v25; // w0
  int v26; // w0
  int v27; // w0
  int v28; // w0
  int v29; // w0
  int v30; // w0
  _BYTE *v31; // x0
  void (__fastcall *v32)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v33; // x11
  unsigned __int64 v34; // x10
  __int64 v35; // x12
  unsigned __int64 v36; // x10
  unsigned __int64 v37; // x9
  __int64 v38; // x15
  __int64 v39; // x15
  __int64 v40; // x16
  unsigned __int64 v41; // x15
  unsigned __int64 v42; // x8
  bool v43; // cc
  unsigned __int64 v44; // x8
  unsigned __int64 v45; // x20
  __int64 v46; // x21
  __int64 v47; // x0
  int v48; // w0
  int v49; // w0
  int v50; // w0
  int v51; // w0
  int v52; // w0
  int v53; // w0
  __int64 v54; // x0
  int v55; // w0
  __int64 v56; // x0
  void (__fastcall *v57)(_QWORD, _QWORD, _BYTE *); // x3
  double result; // d0
  _QWORD v59[3]; // [xsp+10h] [xbp-40h]

  v3 = 0;
  v4 = a1 + 0x2000;
  v5 = *(_QWORD *)(a1 + 704);
  v6 = *(_QWORD *)(a1 + 712);
  v7 = *(_QWORD *)(a1 + 8304);
  v8 = v6 == 0;
  v9 = 1;
  do
  {
    v10 = v9;
    if ( !v8 )
    {
      v11 = *(_QWORD *)(a1 + 8312 + 8 * v3);
      if ( v11 < v7 )
        v7 = v11;
    }
    v9 = 0;
    v8 = 0;
    v3 = 1;
  }
  while ( (v10 & 1) != 0 );
  if ( v7 == -1 )
  {
    if ( v5 && *(_QWORD *)(v5 + 1520)
      || v6 && *(_QWORD *)(v6 + 1520)
      || *(_QWORD *)(a1 + 2240) && (*(_BYTE *)(a1 + 9984) & 0x80) != 0
      || !*(_DWORD *)(a1 + 9992) && (*(_WORD *)(a1 + 9984) & 0x4080) == 0 )
    {
      v33 = 0;
      v59[0] = *(_QWORD *)(a1 + 704);
      v59[1] = v6;
      v59[2] = a1 + 720;
      v34 = 4LL * *(_QWORD *)(a1 + 8240);
      if ( v34 <= 0xF4240 )
        v34 = 1000000;
      v35 = *(_QWORD *)(a1 + 8264);
      v36 = (v34 + *(_QWORD *)(a1 + 8232)) << v35;
      v37 = -1;
      do
      {
        v38 = v59[v33];
        if ( v38 )
        {
          if ( *(_QWORD *)(v38 + 1520) )
          {
            v39 = *(_QWORD *)(a1 + 8280 + v33 * 8);
            if ( v39 != -1 )
            {
              if ( v33 == 2 )
              {
                if ( (*(_BYTE *)(a1 + 9984) & 0x80) == 0 )
                  break;
                v40 = *(_QWORD *)(a1 + 7312);
                if ( !v40 )
                  sub_100529748();
                v41 = v39 + v36 + (*(_QWORD *)(v40 + 272) << v35);
              }
              else
              {
                v41 = v39 + v36;
              }
              if ( v41 < v37 )
                v37 = v41;
            }
          }
        }
        ++v33;
      }
      while ( v33 != 3 );
      v42 = v36 + a2;
      if ( v37 != -1 )
        v42 = v37;
      *(_QWORD *)(a1 + 8272) = v42;
      v43 = v42 > a2;
      v44 = (v42 - a2) / 0xF4240;
      if ( v43 )
        v45 = v44;
      else
        v45 = 0;
      if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 8) != 0 )
      {
        v46 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
        v47 = ngtcp2_log_timestamp(a1 + 8472);
        v48 = ngtcp2_fmt_write_uint64w(v46, v47, 8);
        v49 = ngtcp2_fmt_write_str(v48, " 0x");
        v50 = ngtcp2_fmt_write_str(v49, (char *)(a1 + 8520));
        v51 = ngtcp2_fmt_write_str(v50, " ");
        v52 = ngtcp2_fmt_write_str(v51, "ldc");
        v53 = ngtcp2_fmt_write_str(v52, " ");
        v54 = ngtcp2_fmt_write_str(v53, "loss_detection_timer=");
        v55 = ngtcp2_fmt_write_uint64(v54, *(_QWORD *)(a1 + 8272));
        v56 = ngtcp2_fmt_write_str(v55, " timeout=");
        v22 = (_BYTE *)ngtcp2_fmt_write_uint64(v56, v45);
LABEL_48:
        *v22 = 0;
        v57 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
        if ( v57 )
          v57(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v22[-*(_QWORD *)(a1 + 8568)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
            *(_QWORD *)(a1 + 8512),
            "%s",
            *(const char **)(a1 + 8568));
      }
    }
    else if ( *(_QWORD *)(a1 + 8272) != -1 )
    {
      if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 8) != 0 )
      {
        v23 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
        v24 = ngtcp2_log_timestamp(a1 + 8472);
        v25 = ngtcp2_fmt_write_uint64w(v23, v24, 8);
        v26 = ngtcp2_fmt_write_str(v25, " 0x");
        v27 = ngtcp2_fmt_write_str(v26, (char *)(a1 + 8520));
        v28 = ngtcp2_fmt_write_str(v27, " ");
        v29 = ngtcp2_fmt_write_str(v28, "ldc");
        v30 = ngtcp2_fmt_write_str(v29, " ");
        v31 = (_BYTE *)ngtcp2_fmt_write_str(v30, "loss detection timer canceled");
        *v31 = 0;
        v32 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
        if ( v32 )
          v32(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v31[-*(_QWORD *)(a1 + 8568)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
            *(_QWORD *)(a1 + 8512),
            "%s",
            *(const char **)(a1 + 8568));
      }
      result = 0.0;
      *(_OWORD *)(v4 + 72) = xmmword_1006699E0;
    }
  }
  else
  {
    *(_QWORD *)(a1 + 8272) = v7;
    if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 8) != 0 )
    {
      v12 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
      v13 = ngtcp2_log_timestamp(a1 + 8472);
      v14 = ngtcp2_fmt_write_uint64w(v12, v13, 8);
      v15 = ngtcp2_fmt_write_str(v14, " 0x");
      v16 = ngtcp2_fmt_write_str(v15, (char *)(a1 + 8520));
      v17 = ngtcp2_fmt_write_str(v16, " ");
      v18 = ngtcp2_fmt_write_str(v17, "ldc");
      v19 = ngtcp2_fmt_write_str(v18, " ");
      v20 = ngtcp2_fmt_write_str(v19, "loss_detection_timer=");
      v21 = ngtcp2_fmt_write_uint64(v20, *(_QWORD *)(a1 + 8272));
      v22 = (_BYTE *)ngtcp2_fmt_write_str(v21, " nonzero crypto loss time");
      goto LABEL_48;
    }
  }
  return result;
}
