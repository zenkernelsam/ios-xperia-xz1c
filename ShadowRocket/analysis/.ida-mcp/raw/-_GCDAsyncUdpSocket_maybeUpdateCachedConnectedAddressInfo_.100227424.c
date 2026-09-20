// -[GCDAsyncUdpSocket maybeUpdateCachedConnectedAddressInfo] @ 0x100227424
void __cdecl -[GCDAsyncUdpSocket maybeUpdateCachedConnectedAddressInfo](GCDAsyncUdpSocket *self, SEL a2)
{
  int socket4FD; // w0
  NSData *v4; // x20
  NSString *v5; // x21
  unsigned __int16 v6; // w22
  int v7; // w24
  int socket6FD; // w0
  NSData *cachedConnectedAddress; // x23
  NSData *v10; // x20
  NSString *cachedConnectedHost; // x0
  socklen_t v12; // [xsp+8h] [xbp-58h] BYREF
  sockaddr v13; // [xsp+Ch] [xbp-54h] BYREF

  if ( !self->cachedConnectedAddress && (self->flags & 8) != 0 )
  {
    socket4FD = self->socket4FD;
    if ( socket4FD == -1 )
    {
      socket6FD = self->socket6FD;
      if ( socket6FD != -1 )
      {
        v12 = 28;
        if ( !getpeername(socket6FD, &v13, &v12) )
        {
          v4 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v13, v12));
          v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "hostFromSockaddr6:", &v13));
          v6 = (unsigned __int16)objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "portFromSockaddr6:", &v13);
          v7 = 30;
          goto LABEL_9;
        }
      }
    }
    else
    {
      v12 = 16;
      if ( !getpeername(socket4FD, &v13, &v12) )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v13, v12));
        v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "hostFromSockaddr4:", &v13));
        v6 = (unsigned __int16)objc_msgSend(-[GCDAsyncUdpSocket class](self, "class"), "portFromSockaddr4:", &v13);
        v7 = 2;
LABEL_9:
        cachedConnectedAddress = self->cachedConnectedAddress;
        self->cachedConnectedAddress = v4;
        v10 = objc_retain(v4);
        objc_release(cachedConnectedAddress);
        cachedConnectedHost = self->cachedConnectedHost;
        self->cachedConnectedHost = v5;
        objc_release(cachedConnectedHost);
        self->cachedConnectedPort = v6;
        self->cachedConnectedFamily = v7;
        objc_release(v10);
        return;
      }
    }
    v4 = 0;
    v5 = 0;
    v6 = 0;
    v7 = 0;
    goto LABEL_9;
  }
}
