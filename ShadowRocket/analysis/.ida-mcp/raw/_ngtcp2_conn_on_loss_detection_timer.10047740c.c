// _ngtcp2_conn_on_loss_detection_timer @ 0x10047740c
__int64 __fastcall ngtcp2_conn_on_loss_detection_timer(__int64 a1, __int64 a2)
{
  __int64 v2; // x23
  __int64 result; // x0
  __int64 v4; // x20
  __int64 v6; // x10
  _QWORD *v7; // x26
  _QWORD *v8; // x24
  unsigned __int64 v9; // x28
  char v10; // w13
  _QWORD *v11; // x12
  _QWORD *v12; // x21
  char v13; // w11
  unsigned __int64 v14; // x10
  __int64 v15; // x22
  __int64 v16; // x0
  int v17; // w0
  int v18; // w0
  int v19; // w0
  int v20; // w0
  int v21; // w0
  int v22; // w0
  _BYTE *v23; // x0
  __int64 (__fastcall *v24)(_QWORD, _QWORD, _BYTE *); // x8
  int v25; // w8
  __int64 v26; // x8
  __int64 v27; // x8
  __int64 v28; // x8
  __int64 v29; // x21
  __int64 v30; // x0
  int v31; // w0
  int v32; // w0
  int v33; // w0
  int v34; // w0
  int v35; // w0
  int v36; // w0
  __int64 v37; // x0
  _BYTE *v38; // x0
  void (__fastcall *v39)(_QWORD, _QWORD, _BYTE *); // x8

  v2 = a1 + 0x2000;
  if ( (unsigned int)(*(_DWORD *)(a1 + 192) - 5) <= 1 )
  {
    *(_OWORD *)(a1 + 8264) = xmmword_1006699E0;
    return 0;
  }
  v4 = a1;
  if ( *(_QWORD *)(a1 + 8272) == -1 )
    return 0;
  v6 = 0;
  v7 = *(_QWORD **)(a1 + 704);
  v8 = *(_QWORD **)(a1 + 712);
  v9 = *(_QWORD *)(a1 + 8304);
  v10 = 1;
  v11 = v8;
  v12 = v7;
  do
  {
    v13 = v10;
    if ( v11 )
    {
      v14 = *(_QWORD *)(a1 + 8312 + 8 * v6);
      if ( v14 < v9 )
      {
        v9 = v14;
        v12 = v11;
      }
    }
    v10 = 0;
    v11 = (_QWORD *)(a1 + 720);
    v6 = 1;
  }
  while ( (v13 & 1) != 0 );
  if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 8) != 0 )
  {
    v15 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
    v16 = ngtcp2_log_timestamp(v4 + 8472);
    v17 = ngtcp2_fmt_write_uint64w(v15, v16, 8);
    v18 = ngtcp2_fmt_write_str(v17, " 0x");
    v19 = ngtcp2_fmt_write_str(v18, (char *)(v4 + 8520));
    v20 = ngtcp2_fmt_write_str(v19, " ");
    v21 = ngtcp2_fmt_write_str(v20, "ldc");
    v22 = ngtcp2_fmt_write_str(v21, " ");
    v23 = (_BYTE *)ngtcp2_fmt_write_str(v22, "loss detection timer fired");
    *v23 = 0;
    v24 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))(v4 + 8472);
    if ( v24 )
      a1 = v24(*(_QWORD *)(v4 + 8512), *(_QWORD *)(v4 + 8568), &v23[-*(_QWORD *)(v4 + 8568)]);
    else
      a1 = (*(__int64 (**)(_QWORD, const char *, ...))(v4 + 8480))(
             *(_QWORD *)(v4 + 8512),
             "%s",
             *(const char **)(v4 + 8568));
  }
  if ( v9 == -1 )
  {
    v25 = *(_DWORD *)(v4 + 9992);
    if ( v25 || (*(_BYTE *)(v4 + 9984) & 1) != 0 && *(_QWORD *)(v4 + 976) && *(_QWORD *)(v4 + 952) )
    {
      if ( v7 && v7[190] )
      {
        v7[191] = 1;
        if ( !v8 )
          sub_100528A50(a1);
        if ( !v25 || !v8[190] )
          goto LABEL_37;
        goto LABEL_33;
      }
      if ( v8 && v8[190] )
      {
        v26 = 2;
LABEL_34:
        v8[191] = v26;
        goto LABEL_37;
      }
      *(_QWORD *)(v4 + 2248) = 2;
    }
    else
    {
      if ( v8[29] )
      {
LABEL_33:
        v26 = 1;
        goto LABEL_34;
      }
      v7[191] = 1;
    }
LABEL_37:
    v27 = *(_QWORD *)(v4 + 8264);
    if ( (unsigned __int64)(v27 + 1) < 0x1E )
      v28 = v27 + 1;
    else
      v28 = 30;
    *(_QWORD *)(v4 + 8264) = v28;
    if ( (*(_QWORD *)(v4 + 8472) || *(_QWORD *)(v4 + 8480)) && (*(_BYTE *)(v2 + 296) & 8) != 0 )
    {
      v29 = ngtcp2_fmt_write_str(*(_QWORD *)(v4 + 8568), "I");
      v30 = ngtcp2_log_timestamp(v4 + 8472);
      v31 = ngtcp2_fmt_write_uint64w(v29, v30, 8);
      v32 = ngtcp2_fmt_write_str(v31, " 0x");
      v33 = ngtcp2_fmt_write_str(v32, (char *)(v4 + 8520));
      v34 = ngtcp2_fmt_write_str(v33, " ");
      v35 = ngtcp2_fmt_write_str(v34, "ldc");
      v36 = ngtcp2_fmt_write_str(v35, " ");
      v37 = ngtcp2_fmt_write_str(v36, "pto_count=");
      v38 = (_BYTE *)ngtcp2_fmt_write_uint64(v37, *(_QWORD *)(v4 + 8264));
      *v38 = 0;
      v39 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(v4 + 8472);
      if ( v39 )
        v39(*(_QWORD *)(v4 + 8512), *(_QWORD *)(v4 + 8568), &v38[-*(_QWORD *)(v4 + 8568)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v4 + 8480))(*(_QWORD *)(v4 + 8512), "%s", *(const char **)(v4 + 8568));
    }
    goto LABEL_46;
  }
  if ( !v12 )
    sub_100528A28(a1);
  result = ngtcp2_rtb_detect_lost_pkt(v12 + 164, v4, v12, v4 + 8216, a2);
  if ( !(_DWORD)result )
  {
LABEL_46:
    ngtcp2_conn_set_loss_detection_timer(v4, a2);
    return 0;
  }
  return result;
}
