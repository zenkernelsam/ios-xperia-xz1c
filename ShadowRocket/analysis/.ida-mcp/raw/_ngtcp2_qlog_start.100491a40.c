// _ngtcp2_qlog_start @ 0x100491a40
_QWORD *__fastcall ngtcp2_qlog_start(_QWORD *result, __int64 *a2, int a3)
{
  _QWORD *v5; // x19
  __int64 v6; // x0
  _BYTE *v7; // x0
  _BYTE *v8; // x0
  const char *v9; // x1
  _BYTE *v10; // x0
  __int64 v11; // x0
  _BYTE *v12; // x0
  __int64 v13; // t1
  __int64 v14; // x0
  __int64 v15; // x0
  _BYTE v16[1024]; // [xsp+8h] [xbp-438h] BYREF

  if ( *result )
  {
    v5 = result;
    v6 = ngtcp2_cpymem(v16, "\x1E{\"qlog_format\":\"JSON-SEQ\",\"qlog_version\":\"0.3\",", 48);
    v7 = (_BYTE *)ngtcp2_cpymem(v6, "\"trace\":{\"vantage_point\":{\"name\":\"ngtcp2\",\"type\":", 49);
    *v7 = 34;
    v8 = v7 + 1;
    if ( a3 )
      v9 = "server";
    else
      v9 = "client";
    v10 = (_BYTE *)ngtcp2_cpymem(v8, v9, 6);
    *v10 = 34;
    v11 = ngtcp2_cpymem(v10 + 1, "},", 2);
    v12 = (_BYTE *)ngtcp2_cpymem(
                     v11,
                     "\"common_fields\":{\"protocol_type\":[\"QUIC\"],\"time_format\":\"relative\",\"reference_time\":0,\"group_id\":",
                     97);
    v13 = *a2;
    *v12 = 34;
    v14 = ngtcp2_encode_hex(v12 + 1, a2 + 1, v13);
    *(_WORD *)v14 = 32034;
    *(_BYTE *)(v14 + 2) = 125;
    v15 = ngtcp2_cpymem(v14 + 3, "}\n", 2);
    return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, _BYTE *, __int64))*v5)(v5[7], 0, v16, v15 - (_QWORD)v16);
  }
  return result;
}
