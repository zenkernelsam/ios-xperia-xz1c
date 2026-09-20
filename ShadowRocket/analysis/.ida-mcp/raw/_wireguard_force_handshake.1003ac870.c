// _wireguard_force_handshake @ 0x1003ac870
__int64 __fastcall wireguard_force_handshake(__int64 a1, __int64 a2)
{
  int v4; // w0
  uint64_t v5; // x0

  if ( *(_BYTE *)(a1 + 212) == 1 )
  {
    *(_BYTE *)(a1 + 1137) = 1;
    *(_DWORD *)(a1 + 1140) = 0;
    if ( *(_DWORD *)(a1 + 268) || *(_DWORD *)(a1 + 272) )
      v4 = sub_1003AC9CC(a1 + 268);
    else
      v4 = 18;
    *(_DWORD *)(a1 + 1144) = v4;
    *(_WORD *)(a1 + 1180) = 0;
    *(_BYTE *)(a1 + 1182) = 0;
  }
  keypair_destroy(a1 + 696);
  keypair_destroy(a1 + 408);
  keypair_destroy(a1 + 552);
  if ( !(unsigned int)wireguard_create_handshake_initiation(a1, a2) )
    return 2;
  *(_BYTE *)(a1 + 1016) = 1;
  *(_BYTE *)(a1 + 1136) = 0;
  v5 = wireguard_sys_now();
  *(_QWORD *)(a1 + 1112) = v5;
  sub_1003AC7F8(a1 + 288, v5);
  *(_QWORD *)(a1 + 1104) = 0;
  *(_OWORD *)(a1 + 1120) = 0u;
  if ( *(_BYTE *)(*(_QWORD *)(a1 + 296) + 212LL) == 1 )
    *(_BYTE *)(a1 + 1180) = 0;
  *(_OWORD *)(a1 + 1017) = *(_OWORD *)(a2 + 116);
  return 1;
}
