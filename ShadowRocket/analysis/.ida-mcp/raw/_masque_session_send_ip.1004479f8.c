// _masque_session_send_ip @ 0x1004479f8 size=0xfc
__int64 __fastcall masque_session_send_ip(__int64 a1, void *a2, size_t a3, __int64 a4)
{
  __int64 v4; // x23
  void *v5; // x22
  __int64 v9; // x0
  void **v10; // x24

  v4 = 4294967294LL;
  if ( !a1 )
    return v4;
  v5 = a2;
  if ( !a2 || !a3 || *(_DWORD *)(a1 + 144) != 5 )
    return v4;
  if ( (*(_BYTE *)(a1 + 73) & 1) == 0 )
  {
    if ( !(unsigned int)masque_ip_is_valid_packet(a2, a3) )
      return v4;
    v10 = (void **)(a1 + 984);
    v4 = masque_reserve_buffer(a1 + 984, a1 + 992, a3);
    if ( (_DWORD)v4 )
      return v4;
    memcpy(*v10, v5, a3);
    v4 = masque_ip_prepare_outbound(*v10, a3);
    if ( (_DWORD)v4 )
      goto LABEL_14;
    v5 = *v10;
  }
  if ( *(_DWORD *)a1 == 1 )
    v9 = masque_h2_send_ip(a1, v5, a3);
  else
    v9 = masque_quic_send_datagram(a1, v5, a3, a4);
  v4 = v9;
LABEL_14:
  if ( (_DWORD)v4 != -9 && (_DWORD)v4 )
    masque_set_error(a1, v4);
  return v4;
}