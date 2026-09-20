// _ngtcp2_qlog_version_negotiation_pkt_received @ 0x100493a24
_BYTE *__fastcall ngtcp2_qlog_version_negotiation_pkt_received(_BYTE *result, __int64 a2, unsigned int *a3, __int64 a4)
{
  _BYTE *v7; // x19
  _BYTE *v8; // x8
  _BYTE *v9; // x8
  _BYTE *v10; // x0
  __int64 v11; // x21
  unsigned int *v12; // x20
  unsigned int v13; // t1
  _BYTE *v14; // x0
  _BYTE *v15; // x0
  unsigned int v16; // [xsp+4h] [xbp-25Ch] BYREF
  _QWORD v17[2]; // [xsp+8h] [xbp-258h] BYREF
  __int64 v18; // [xsp+18h] [xbp-248h]
  _BYTE *v19; // [xsp+20h] [xbp-240h]
  _BYTE v20[512]; // [xsp+28h] [xbp-238h] BYREF

  if ( *(_QWORD *)result )
  {
    v7 = result;
    ngtcp2_buf_init(v17, (__int64)v20, 512);
    v8 = v19++;
    *v8 = 30;
    v9 = v19++;
    *v9 = 123;
    v19 = (_BYTE *)sub_100493200(v7, v19);
    v19 = (_BYTE *)ngtcp2_cpymem(v19, ",\"name\":\"transport:packet_received\",\"data\":{\"header\":", 53);
    v19 = (_BYTE *)sub_1004935FC(v19, a2);
    result = (_BYTE *)ngtcp2_cpymem(v19, ",\"supported_versions\":[", 23);
    v19 = result;
    if ( a4 )
    {
      if ( v17[1] - (_QWORD)result < (unsigned __int64)(11 * a4 + 3) )
        return result;
      v16 = bswap32(*a3);
      *result = 34;
      v10 = (_BYTE *)ngtcp2_encode_hex(result + 1, &v16, 4);
      *v10 = 34;
      result = v10 + 1;
      v19 = result;
      v11 = a4 - 1;
      if ( v11 )
      {
        v12 = a3 + 1;
        do
        {
          v19 = result + 1;
          *result = 44;
          v13 = *v12++;
          v16 = bswap32(v13);
          v14 = v19;
          *v19 = 34;
          v15 = (_BYTE *)ngtcp2_encode_hex(v14 + 1, &v16, 4);
          *v15 = 34;
          result = v15 + 1;
          v19 = result;
          --v11;
        }
        while ( v11 );
      }
    }
    v19 = (_BYTE *)ngtcp2_cpymem(result, "]}}\n", 4);
    return (_BYTE *)(*(__int64 (__fastcall **)(_QWORD, _QWORD, __int64, _BYTE *))v7)(
                      *((_QWORD *)v7 + 7),
                      0,
                      v18,
                      &v19[-v18]);
  }
  return result;
}
