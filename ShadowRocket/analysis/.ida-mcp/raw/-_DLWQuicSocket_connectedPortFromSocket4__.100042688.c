// -[DLWQuicSocket connectedPortFromSocket4:] @ 0x100042688
unsigned __int16 __cdecl -[DLWQuicSocket connectedPortFromSocket4:](DLWQuicSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+4h] [xbp-2Ch] BYREF
  sockaddr v6; // [xsp+8h] [xbp-28h] BYREF

  v5 = 16;
  if ( getpeername(a3, &v6, &v5) < 0 )
    return 0;
  else
    return (unsigned __int16)objc_msgSend((id)objc_opt_class(self), "portFromSockaddr4:", &v6);
}
