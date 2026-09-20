// -[GCDAsyncUdpSocket maybeUpdateCachedLocalAddress6Info] @ 0x100226480
void __cdecl -[GCDAsyncUdpSocket maybeUpdateCachedLocalAddress6Info](GCDAsyncUdpSocket *self, SEL a2)
{
  NSData **p_cachedLocalAddress6; // x20
  __int64 socket6FD; // x5
  unsigned int v5; // w25
  id v6; // x22
  id v7; // x21
  id v8; // x24
  id v9; // x23
  id v10; // [xsp+8h] [xbp-58h] BYREF
  id v11; // [xsp+10h] [xbp-50h] BYREF
  unsigned __int16 v12; // [xsp+1Eh] [xbp-42h] BYREF

  p_cachedLocalAddress6 = &self->cachedLocalAddress6;
  if ( !self->cachedLocalAddress6 && (self->flags & 2) != 0 )
  {
    socket6FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket6FD != -1 )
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
             socket6FD,
             30);
      v6 = v11;
      v7 = objc_retain(v11);
      v8 = v10;
      v9 = objc_retain(v10);
      if ( v5 )
      {
        objc_storeStrong((id *)p_cachedLocalAddress6, v6);
        objc_storeStrong((id *)&self->cachedLocalHost6, v8);
        self->cachedLocalPort6 = v12;
      }
      objc_release(v9);
      objc_release(v7);
    }
  }
}
