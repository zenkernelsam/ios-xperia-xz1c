// -[GCDSSLFragment beginRawWriteWithBuffer:length:] @ 0x100236980
void __cdecl -[GCDSSLFragment beginRawWriteWithBuffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned int v7; // w0
  __int16 v8; // w8

  -[GCDSSLFragment beginWriteStateWithBuffer:length:](self, "beginWriteStateWithBuffer:length:");
  if ( !-[GCDSSLFragment shouldBypassFragmentation](self, "shouldBypassFragmentation") )
  {
    v7 = -[GCDSSLFragment shouldRewriteRawTLSRecordForBuffer:length:](
           self,
           "shouldRewriteRawTLSRecordForBuffer:length:",
           a3,
           a4);
    self->_rewriteRecord = v7;
    if ( v7 )
    {
      v8 = *(_WORD *)a3;
      self->_tls_header[2] = a3[2];
      *(_WORD *)self->_tls_header = v8;
    }
  }
}
