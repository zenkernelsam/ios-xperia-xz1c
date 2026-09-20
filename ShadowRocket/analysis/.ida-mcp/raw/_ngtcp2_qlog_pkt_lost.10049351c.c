// _ngtcp2_qlog_pkt_lost @ 0x10049351c
_QWORD *__fastcall ngtcp2_qlog_pkt_lost(_QWORD *result, __int64 a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  __int64 v7; // x0
  _OWORD v8[4]; // [xsp+0h] [xbp-1A0h] BYREF
  __int128 v9; // [xsp+40h] [xbp-160h]
  __int128 v10; // [xsp+50h] [xbp-150h]
  __int128 v11; // [xsp+60h] [xbp-140h]
  _WORD v12[128]; // [xsp+78h] [xbp-128h] BYREF

  if ( *result )
  {
    v3 = result;
    v12[0] = 31518;
    v4 = sub_100493200();
    v5 = ngtcp2_cpymem(v4, ",\"name\":\"recovery:packet_lost\",\"data\":{\"header\":", 48);
    v10 = 0u;
    v11 = 0u;
    memset(v8, 0, sizeof(v8));
    v9 = 0u;
    *(_QWORD *)&v9 = *(_QWORD *)(a2 + 8);
    WORD6(v11) = *(_WORD *)(a2 + 16);
    v6 = sub_1004935FC(v5, v8);
    v7 = ngtcp2_cpymem(v6, "}}\n", 3);
    return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, _WORD *, __int64))*v3)(v3[7], 0, v12, v7 - (_QWORD)v12);
  }
  return result;
}
