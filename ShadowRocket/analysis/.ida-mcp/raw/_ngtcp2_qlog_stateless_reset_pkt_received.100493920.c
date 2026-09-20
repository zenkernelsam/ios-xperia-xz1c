// _ngtcp2_qlog_stateless_reset_pkt_received @ 0x100493920
_QWORD *__fastcall ngtcp2_qlog_stateless_reset_pkt_received(_QWORD *result, __int64 a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x0
  __int64 v5; // x0
  _WORD *v6; // x0
  __int64 v7; // x0
  _BYTE *v8; // x0
  __int64 v9; // x0
  __int16 v10; // [xsp+8h] [xbp-138h] BYREF
  _BYTE v11[6]; // [xsp+Ah] [xbp-136h] BYREF

  if ( *result )
  {
    v3 = result;
    v10 = 31518;
    v4 = sub_100493200(result, v11);
    v5 = ngtcp2_cpymem(v4, ",\"name\":\"transport:packet_received\",\"data\":{\"header\":", 53);
    v6 = (_WORD *)sub_1004935FC(v5, &unk_10066FC10);
    *v6 = 8748;
    v7 = ngtcp2_cpymem(v6 + 1, "stateless_reset_token", 21);
    *(_WORD *)v7 = 14882;
    *(_BYTE *)(v7 + 2) = 34;
    v8 = (_BYTE *)ngtcp2_encode_hex(v7 + 3, a2, 16);
    *v8 = 34;
    v9 = ngtcp2_cpymem(v8 + 1, "}}\n", 3);
    return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, __int16 *, __int64))*v3)(
                       v3[7],
                       0,
                       &v10,
                       v9 - (_QWORD)&v10);
  }
  return result;
}
