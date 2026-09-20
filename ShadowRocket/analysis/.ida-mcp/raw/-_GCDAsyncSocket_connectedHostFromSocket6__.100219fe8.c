// -[GCDAsyncSocket connectedHostFromSocket6:] @ 0x100219fe8
id __cdecl -[GCDAsyncSocket connectedHostFromSocket6:](GCDAsyncSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+0h] [xbp-30h] BYREF
  sockaddr v6; // [xsp+4h] [xbp-2Ch] BYREF

  v5 = 28;
  if ( getpeername(a3, &v6, &v5) < 0 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncSocket class](self, "class"), "hostFromSockaddr6:", &v6)));
}
