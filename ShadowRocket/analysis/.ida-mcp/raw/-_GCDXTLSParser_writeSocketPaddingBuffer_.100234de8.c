// -[GCDXTLSParser writeSocketPaddingBuffer] @ 0x100234de8
void __cdecl -[GCDXTLSParser writeSocketPaddingBuffer](GCDXTLSParser *self, SEL a2)
{
  unsigned __int64 v3; // x20
  char *v4; // x21
  __int64 v5; // x22
  __int64 v6; // [xsp+8h] [xbp-28h] BYREF

  v6 = 0;
  v3 = -[GCDAsyncSocketPreBuffer availableBytes](self->_paddingBuffer, "availableBytes");
  v4 = -[GCDAsyncSocketPreBuffer readBuffer](self->_paddingBuffer, "readBuffer");
  -[GCDXTLSParser setResult:](self, "setResult:", 0);
  while ( v3 )
  {
    v5 = -[GCDAsyncSocket ssl_write:length:processed:](self->_socket, "ssl_write:length:processed:", v4, v3, &v6);
    if ( v6 )
      -[GCDAsyncSocketPreBuffer didRead:](self->_paddingBuffer, "didRead:");
    if ( (_DWORD)v5 )
    {
      -[GCDXTLSParser setResult:](self, "setResult:", v5);
      return;
    }
    v4 += v6;
    v3 -= v6;
    if ( !v3 )
      return;
  }
}
