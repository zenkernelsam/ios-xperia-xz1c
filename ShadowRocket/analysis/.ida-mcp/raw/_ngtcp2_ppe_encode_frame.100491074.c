// _ngtcp2_ppe_encode_frame @ 0x100491074
__int64 __fastcall ngtcp2_ppe_encode_frame(_QWORD *a1, _QWORD *a2)
{
  __int64 v3; // x8
  _BYTE *v4; // x0
  unsigned __int64 v5; // x8
  unsigned __int64 v6; // x9
  __int64 result; // x0
  __int64 v8; // x8

  v3 = a1[1];
  v4 = (_BYTE *)a1[3];
  v5 = v3 - (_QWORD)v4;
  v6 = *(_QWORD *)(a1[4] + 8LL);
  if ( v5 <= v6 )
    return 4294967094LL;
  result = ngtcp2_pkt_encode_frame(v4, v5 - v6, a2);
  if ( (result & 0x8000000000000000LL) == 0 )
  {
    v8 = a1[3] + result;
    a1[3] = v8;
    return 0;
  }
  return result;
}
