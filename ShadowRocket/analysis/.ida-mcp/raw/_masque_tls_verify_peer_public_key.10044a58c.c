// _masque_tls_verify_peer_public_key @ 0x10044a58c
__int64 __fastcall masque_tls_verify_peer_public_key(__int64 a1)
{
  __int64 v2; // x0
  __int64 v3; // x21
  __int64 v4; // x20
  int v5; // w21

  if ( !a1 )
    return 4294967294LL;
  if ( !*(_QWORD *)(a1 + 496) )
    return 4294967294LL;
  if ( (*(_BYTE *)(a1 + 72) & 1) != 0 || !*(_QWORD *)(a1 + 512) )
    return 0;
  v2 = sub_100368F08();
  if ( v2 )
  {
    v3 = v2;
    v4 = sub_1002FF91C();
    sub_10030A26C(v3);
    if ( v4 )
    {
      v5 = sub_1002CA334(v4, *(_QWORD *)(a1 + 512));
      sub_1002CA1D0(v4);
      if ( v5 == 1 )
        return 0;
      if ( *(_BYTE *)(a1 + 128) == 1 )
      {
        if ( *(_QWORD *)(a1 + 136) )
          masque_log_write(a1, 0, "masque tls: peer public key mismatch");
      }
    }
    else if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
    {
      masque_log_write(a1, 0, "masque tls: failed to extract peer public key");
    }
  }
  else if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
  {
    masque_log_write(a1, 0, "masque tls: peer certificate missing");
  }
  return 4294967292LL;
}
