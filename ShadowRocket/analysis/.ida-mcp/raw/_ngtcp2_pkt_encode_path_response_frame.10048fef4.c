// _ngtcp2_pkt_encode_path_response_frame @ 0x10048fef4
__int64 __fastcall ngtcp2_pkt_encode_path_response_frame(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  if ( a2 < 9 )
    return -202;
  *a1 = 27;
  if ( ngtcp2_cpymem(a1 + 1, a3 + 8, 8) - (_QWORD)a1 != 9 )
    sub_10052B188();
  return 9;
}
