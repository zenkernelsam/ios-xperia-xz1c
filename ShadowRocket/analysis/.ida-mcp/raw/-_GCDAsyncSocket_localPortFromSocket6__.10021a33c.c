// -[GCDAsyncSocket localPortFromSocket6:] @ 0x10021a33c
unsigned __int16 __cdecl -[GCDAsyncSocket localPortFromSocket6:](GCDAsyncSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+0h] [xbp-30h] BYREF
  sockaddr v6; // [xsp+4h] [xbp-2Ch] BYREF

  v5 = 28;
  if ( getsockname(a3, &v6, &v5) < 0 )
    return 0;
  else
    return (unsigned __int16)objc_msgSend(-[GCDAsyncSocket class](self, "class"), "portFromSockaddr6:", &v6);
}
