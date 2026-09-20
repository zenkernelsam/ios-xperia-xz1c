// _ngtcp2_qlog_retry_pkt_received @ 0x1004937a0
_QWORD *__fastcall ngtcp2_qlog_retry_pkt_received(_QWORD *result, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x19
  _BYTE *v6; // x8
  _BYTE *v7; // x8
  _BYTE *v8; // x0
  __int64 v9; // x20
  __int64 v10; // x21
  __int64 v11; // x0
  _BYTE *v12; // x0
  _QWORD v13[2]; // [xsp+8h] [xbp-458h] BYREF
  __int64 v14; // [xsp+18h] [xbp-448h]
  __int64 v15; // [xsp+20h] [xbp-440h]
  _BYTE v16[1024]; // [xsp+28h] [xbp-438h] BYREF

  if ( *result )
  {
    v5 = result;
    ngtcp2_buf_init(v13, (__int64)v16, 1024);
    v6 = (_BYTE *)v15++;
    *v6 = 30;
    v7 = (_BYTE *)v15++;
    *v7 = 123;
    v15 = sub_100493200(v5, v15);
    result = (_QWORD *)ngtcp2_cpymem(v15, ",\"name\":\"transport:packet_received\",\"data\":{\"header\":", 53);
    v15 = (__int64)result;
    if ( v13[1] - (_QWORD)result >= (unsigned __int64)(2LL * (*(_QWORD *)(a3 + 40) + *(_QWORD *)(a2 + 80)) + 124) )
    {
      v15 = sub_1004935FC(result, a2);
      v8 = (_BYTE *)ngtcp2_cpymem(v15, ",\"retry_token\":{", 16);
      v15 = (__int64)v8;
      v10 = *(_QWORD *)(a3 + 32);
      v9 = *(_QWORD *)(a3 + 40);
      *v8 = 34;
      v11 = ngtcp2_cpymem(v8 + 1, "data", 4);
      *(_WORD *)v11 = 14882;
      *(_BYTE *)(v11 + 2) = 34;
      v12 = (_BYTE *)ngtcp2_encode_hex(v11 + 3, v10, v9);
      *v12 = 34;
      v15 = (__int64)(v12 + 1);
      v15 = ngtcp2_cpymem(v12 + 1, "}}}\n", 4);
      return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, __int64, __int64))*v5)(v5[7], 0, v14, v15 - v14);
    }
  }
  return result;
}
