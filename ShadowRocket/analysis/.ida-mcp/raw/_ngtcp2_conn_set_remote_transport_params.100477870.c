// _ngtcp2_conn_set_remote_transport_params @ 0x100477870
__int64 __fastcall ngtcp2_conn_set_remote_transport_params(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x21
  __int64 v8; // x0
  int v9; // w0
  int v10; // w0
  int v11; // w0
  int v12; // w0
  int v13; // w0
  int v14; // w0
  __int64 v15; // x0
  _BYTE *v16; // x0
  void (__fastcall *v17)(_QWORD, _QWORD, _BYTE *); // x8

  if ( (*(_BYTE *)(a1 + 9984) & 4) != 0 )
    return 0;
  if ( !*(_BYTE *)(a2 + 291) )
    return 4294967081LL;
  if ( *(_QWORD *)(a2 + 256) < 2u
    || !ngtcp2_cid_eq((size_t *)(a1 + 2304), (_QWORD *)(a2 + 128))
    || *(_QWORD *)(a2 + 248) < 0x4B0u )
  {
    return 4294967071LL;
  }
  if ( *(_DWORD *)(a1 + 9992) )
  {
    if ( *(_BYTE *)(a2 + 290) || *(_BYTE *)(a2 + 288) || *(_BYTE *)(a2 + 293) || *(_BYTE *)(a2 + 292) )
      return 4294967071LL;
    if ( *(_BYTE *)(a2 + 336) )
    {
      if ( !(unsigned int)sub_100477B30(*(_QWORD *)(a2 + 320), *(_QWORD *)(a2 + 328), *(unsigned int *)(a2 + 312)) )
        return 4294967071LL;
      if ( *(_DWORD *)(a2 + 312) != *(_DWORD *)(a1 + 9976) )
        return 4294967059LL;
      v6 = ngtcp2_conn_server_negotiate_version(a1, a2 + 312);
      *(_DWORD *)(a1 + 9980) = v6;
      if ( (_DWORD)v6 != *(_DWORD *)(a1 + 9976) )
      {
        result = sub_100477BA8(a1, v6, a1 + 576);
        if ( (_DWORD)result )
          return result;
        LODWORD(v6) = *(_DWORD *)(a1 + 9980);
      }
    }
    else
    {
      LODWORD(v6) = *(_DWORD *)(a1 + 9976);
      *(_DWORD *)(a1 + 9980) = v6;
    }
    *(_DWORD *)(a1 + 7248) = v6;
    if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 1) != 0 )
    {
      v7 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
      v8 = ngtcp2_log_timestamp(a1 + 8472);
      v9 = ngtcp2_fmt_write_uint64w(v7, v8, 8);
      v10 = ngtcp2_fmt_write_str(v9, " 0x");
      v11 = ngtcp2_fmt_write_str(v10, (char *)(a1 + 8520));
      v12 = ngtcp2_fmt_write_str(v11, " ");
      v13 = ngtcp2_fmt_write_str(v12, "con");
      v14 = ngtcp2_fmt_write_str(v13, " ");
      v15 = ngtcp2_fmt_write_str(v14, "the negotiated version is 0x");
      v16 = (_BYTE *)ngtcp2_fmt_write_hexw(v15, *(unsigned int *)(a1 + 9980), 8);
      *v16 = 0;
      v17 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
      if ( v17 )
        v17(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v16[-*(_QWORD *)(a1 + 8568)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(*(_QWORD *)(a1 + 8512), "%s", *(const char **)(a1 + 8568));
    }
  }
  else
  {
    result = sub_100477BD8(a1, a2);
    if ( (_DWORD)result )
      return result;
  }
  ngtcp2_log_remote_tp(a1 + 8472, a2);
  v5 = ngtcp2_qlog_parameters_set_transport_params(a1 + 8576, a2);
  if ( *(_DWORD *)(a1 + 9992) )
  {
    if ( *(_QWORD *)(a1 + 952) )
      goto LABEL_18;
LABEL_21:
    if ( *(_QWORD *)(a1 + 7320) )
      sub_100528AC8(v5);
    result = ngtcp2_transport_params_copy_new(a1 + 7320, a2, *(_QWORD *)(a1 + 9920));
    if ( !(_DWORD)result )
      goto LABEL_23;
    return result;
  }
  if ( !*(_QWORD *)(a1 + 976) )
    goto LABEL_21;
LABEL_18:
  ngtcp2_transport_params_del(*(_QWORD *)(a1 + 7312), *(_QWORD *)(a1 + 9920));
  *(_QWORD *)(a1 + 7312) = 0;
  result = ngtcp2_transport_params_copy_new(a1 + 7312, a2, *(_QWORD *)(a1 + 9920));
  if ( !(_DWORD)result )
  {
    sub_1004767A8(a1);
    *(_QWORD *)(a1 + 5960) = *(_QWORD *)(*(_QWORD *)(a1 + 7312) + 216LL);
LABEL_23:
    *(_DWORD *)(a1 + 9984) |= 4u;
    return 0;
  }
  return result;
}
