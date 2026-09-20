// -[GCDAsyncUdpSocket isConnectedToAddress4:] @ 0x100225414
bool __cdecl -[GCDAsyncUdpSocket isConnectedToAddress4:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  _DWORD *v4; // x20
  _DWORD *v5; // x0

  if ( self->cachedConnectedFamily != 2 )
    return 0;
  v4 = objc_msgSend(objc_retainAutorelease(a3), "bytes");
  v5 = -[NSData bytes](self->cachedConnectedAddress, "bytes");
  return v4[1] == v5[1] && *((unsigned __int16 *)v4 + 1) == *((unsigned __int16 *)v5 + 1);
}
