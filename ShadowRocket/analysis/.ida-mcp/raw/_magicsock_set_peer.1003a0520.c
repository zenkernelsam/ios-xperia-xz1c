// _magicsock_set_peer @ 0x1003a0520
__int64 __fastcall magicsock_set_peer(__int64 a1, _QWORD *a2, _QWORD *a3, int a4)
{
  __int64 result; // x0
  unsigned int v7; // w0
  __int64 peer_by_index; // x8

  result = 0;
  if ( a1 && a2 )
  {
    v7 = endpoint_add_peer(*(_QWORD *)(a1 + 263824), a2, a3);
    if ( (v7 & 0x80000000) != 0 )
    {
      return 0;
    }
    else
    {
      peer_by_index = endpoint_get_peer_by_index(*(_QWORD *)(a1 + 263824), v7);
      result = 1;
      if ( a4 )
      {
        if ( peer_by_index )
        {
          endpoint_set_home_derp(peer_by_index, a4);
          return 1;
        }
      }
    }
  }
  return result;
}
