// _masque_session_next_timeout @ 0x100447b88 size=0x24
__int64 __fastcall masque_session_next_timeout(_DWORD *a1)
{
  if ( !a1 )
    return -1;
  if ( *a1 == 1 )
    return 0x7FFFFFFFFFFFFFFFLL;
  return masque_quic_next_timeout();
}