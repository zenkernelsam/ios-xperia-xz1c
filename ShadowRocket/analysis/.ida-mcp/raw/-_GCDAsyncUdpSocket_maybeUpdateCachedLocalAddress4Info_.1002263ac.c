// -[GCDAsyncUdpSocket maybeUpdateCachedLocalAddress4Info] @ 0x1002263ac
void __cdecl -[GCDAsyncUdpSocket maybeUpdateCachedLocalAddress4Info](GCDAsyncUdpSocket *self, SEL a2)
{
  NSData **p_cachedLocalAddress4; // x20
  __int64 socket4FD; // x5
  unsigned int v5; // w25
  id v6; // x22
  id v7; // x21
  id v8; // x24
  id v9; // x23
  id v10; // [xsp+8h] [xbp-58h] BYREF
  id v11; // [xsp+10h] [xbp-50h] BYREF
  unsigned __int16 v12; // [xsp+1Eh] [xbp-42h] BYREF

  p_cachedLocalAddress4 = &self->cachedLocalAddress4;
  if ( !self->cachedLocalAddress4 && (self->flags & 2) != 0 )
  {
    socket4FD = (unsigned int)self->socket4FD;
    if ( (_DWORD)socket4FD != -1 )
    {
      v12 = 0;
      v10 = 0;
      v11 = 0;
      v5 = -[GCDAsyncUdpSocket getLocalAddress:host:port:forSocket:withFamily:](
             self,
             "getLocalAddress:host:port:forSocket:withFamily:",
             &v11,
             &v10,
             &v12,
             socket4FD,
             2);
      v6 = v11;
      v7 = objc_retain(v11);
      v8 = v10;
      v9 = objc_retain(v10);
      if ( v5 )
      {
        objc_storeStrong((id *)p_cachedLocalAddress4, v6);
        objc_storeStrong((id *)&self->cachedLocalHost4, v8);
        self->cachedLocalPort4 = v12;
      }
      objc_release(v9);
      objc_release(v7);
    }
  }
}
