// _tunnel_packet_is_handshake_initiation @ 0x1003ab9e8 size=0x34
bool __fastcall tunnel_packet_is_handshake_initiation(__int64 a1, __int64 a2, unsigned int a3)
{
  _BOOL8 result; // x0

  result = 0;
  if ( a1 )
  {
    if ( a2 )
      return (unsigned int)wireguard_get_message_type(a1, a2, a3) == 1;
  }
  return result;
}