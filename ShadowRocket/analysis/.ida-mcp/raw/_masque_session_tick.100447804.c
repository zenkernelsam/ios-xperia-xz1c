// _masque_session_tick @ 0x100447804 size=0x158
__int64 __fastcall masque_session_tick(__int64 a1, __int64 a2)
{
  __int64 v4; // x0
  void (__fastcall *v6)(_QWORD, __int64); // x8
  int v7; // w8

  if ( !a1 )
    return -1;
  *(_QWORD *)(a1 + 480) = a2;
  if ( *(_DWORD *)a1 == 1 )
  {
    v4 = masque_h2_tick(a1, a2);
    if ( !(_DWORD)v4 )
      return 0x7FFFFFFFFFFFFFFFLL;
    goto LABEL_26;
  }
  if ( *(_DWORD *)(a1 + 144) == 3 && *(_QWORD *)(a1 + 528) && (unsigned int)ngtcp2_conn_get_handshake_completed() )
  {
    v4 = masque_tls_verify_peer_public_key(a1);
    if ( (_DWORD)v4 )
      goto LABEL_26;
    v4 = masque_h3_init(a1);
    if ( (_DWORD)v4 )
      goto LABEL_26;
    if ( *(_DWORD *)(a1 + 144) != 4 )
    {
      *(_DWORD *)(a1 + 144) = 4;
      v6 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 120);
      if ( v6 )
        v6(*(_QWORD *)(a1 + 96), 4);
    }
  }
  if ( *(_QWORD *)(a1 + 528) )
  {
    v4 = masque_quic_handle_expiry(a1, a2);
    if ( (_DWORD)v4 )
      goto LABEL_26;
  }
  v7 = *(_DWORD *)(a1 + 144);
  if ( v7 == 4 )
  {
    if ( *(_BYTE *)(a1 + 688) != 1 || (*(_QWORD *)(a1 + 520) & 0x8000000000000000LL) == 0 )
      goto LABEL_24;
    v4 = masque_h3_submit_connect(a1);
    if ( (_DWORD)v4 )
      goto LABEL_26;
    v7 = *(_DWORD *)(a1 + 144);
  }
  if ( v7 == 5 && (*(_BYTE *)(a1 + 690) & 1) == 0 )
  {
    v4 = masque_h3_advertise_default_routes(a1);
    if ( !(_DWORD)v4 )
    {
      *(_BYTE *)(a1 + 690) = 1;
      goto LABEL_24;
    }
LABEL_26:
    masque_set_error(a1, v4);
    return -1;
  }
LABEL_24:
  v4 = masque_h3_write_streams(a1, a2);
  if ( (_DWORD)v4 )
    goto LABEL_26;
  v4 = masque_quic_flush(a1, a2);
  if ( (_DWORD)v4 )
    goto LABEL_26;
  return masque_quic_next_timeout(a1, a2);
}