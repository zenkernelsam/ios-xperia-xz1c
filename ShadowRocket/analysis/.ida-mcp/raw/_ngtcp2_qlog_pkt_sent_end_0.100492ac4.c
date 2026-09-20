// _ngtcp2_qlog_pkt_sent_end_0 @ 0x100492ac4
_QWORD *__fastcall ngtcp2_qlog_pkt_sent_end_0(_QWORD *result, __int64 a2, __int64 a3)
{
  _QWORD *v4; // x19
  __int64 v5; // x8
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x0

  if ( *result )
  {
    v4 = result;
    v5 = result[6];
    if ( result[4] - v5 >= (unsigned __int64)(2LL * *(_QWORD *)(a2 + 80) + 146) )
    {
      if ( v5 == result[5] )
        sub_10052B660();
      if ( *(_BYTE *)(v5 - 1) == 44 )
        v7 = v5 - 1;
      else
        v7 = result[6];
      v8 = ngtcp2_cpymem(v7, "],\"header\":", 11);
      v9 = sub_1004935FC(v8, a2);
      v10 = ngtcp2_cpymem(v9, ",\"raw\":{\"length\":", 17);
      v11 = ngtcp2_encode_uint(v10, a3);
      v12 = ngtcp2_cpymem(v11, "}}}\n", 4);
      v4[6] = v12;
      return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, _QWORD, __int64))*v4)(v4[7], 0, v4[5], v12 - v4[5]);
    }
  }
  return result;
}
