// -[GCDAsyncUdpSocket isConnectedToAddress6:] @ 0x100225484
bool __cdecl -[GCDAsyncUdpSocket isConnectedToAddress6:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  _QWORD *v4; // x19
  _QWORD *v5; // x0

  if ( self->cachedConnectedFamily != 30 )
    return 0;
  v4 = objc_msgSend(objc_retainAutorelease(a3), "bytes");
  v5 = -[NSData bytes](self->cachedConnectedAddress, "bytes");
  return v4[1] == v5[1] && v4[2] == v5[2] && *((unsigned __int16 *)v4 + 1) == *((unsigned __int16 *)v5 + 1);
}
