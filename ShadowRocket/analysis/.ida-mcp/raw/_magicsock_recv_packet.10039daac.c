// _magicsock_recv_packet @ 0x10039daac
__int64 __fastcall magicsock_recv_packet(__int64 a1, _DWORD *a2, __int64 a3, __int64 a4)
{
  if ( !a1 || !a2 || !a3 || !a4 )
    return 0;
  ++*(_QWORD *)(a1 + 586184);
  if ( *a2 != 2 )
  {
    if ( *a2 == 3 )
      return magicsock_handle_disco();
    return 0;
  }
  return magicsock_handle_stun();
}
