// _ngtcp2_pkt_decode_padding_frame @ 0x10048e664
__int64 __fastcall ngtcp2_pkt_decode_padding_frame(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x9
  __int64 v4; // x10
  int v5; // t1

  if ( !a3 )
    sub_10052AC60();
  v3 = a3 - 1;
  v4 = a2;
  while ( v3 )
  {
    v5 = *(unsigned __int8 *)++v4;
    --v3;
    if ( v5 )
      goto LABEL_7;
  }
  v4 = a2 + a3;
LABEL_7:
  *a1 = 0;
  a1[1] = v4 - a2;
  return v4 - a2;
}
