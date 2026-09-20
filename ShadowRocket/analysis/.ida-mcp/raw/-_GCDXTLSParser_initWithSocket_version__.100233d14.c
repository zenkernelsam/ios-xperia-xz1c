// -[GCDXTLSParser initWithSocket:version:] @ 0x100233d14
GCDXTLSParser *__cdecl -[GCDXTLSParser initWithSocket:version:](GCDXTLSParser *self, SEL a2, id a3, unsigned __int8 a4)
{
  int v4; // w20
  GCDXTLSParser *v6; // x0
  GCDXTLSParser *v7; // x19
  ssl_record_context_s *v8; // x20
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v4 = a4;
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___GCDXTLSParser;
  v6 = -[GCDXTLSParser init](&v10, "init");
  v7 = v6;
  if ( v6 )
  {
    v6->_version = v4;
    v6->_socket = (GCDAsyncSocket *)a3;
    if ( v4 == 1 )
    {
      v6->_reader = (ssl_record_context_s *)calloc(1u, 0x13u);
      v7->_writer = (ssl_record_context_s *)calloc(1u, 0x13u);
    }
    else
    {
      v8 = (ssl_record_context_s *)calloc(1u, 0x23u);
      v7->_reader = v8;
      v7->_writer = (ssl_record_context_s *)calloc(1u, 0x23u);
      v8->var3 = 21;
      v7->_numberOfPacketToFilter = 8;
    }
  }
  return v7;
}
