// -[GCDSSLFragment writeRawBuffer:buffer:length:] @ 0x100236cc4
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDSSLFragment writeRawBuffer:buffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5)
{
  __int64 v7; // x22
  signed __int64 result; // x0

  v7 = *(_QWORD *)&a3;
  if ( self->_length == self->_written )
    -[GCDSSLFragment beginRawWriteWithBuffer:length:](self, "beginRawWriteWithBuffer:length:", a4, a5);
  if ( !-[GCDSSLFragment shouldBypassFragmentation](self, "shouldBypassFragmentation") )
  {
    if ( !self->_rewriteRecord )
      return -[GCDSSLFragment writePassthroughSegment:buffer:length:adjustOffset:](
               self,
               "writePassthroughSegment:buffer:length:adjustOffset:",
               v7,
               a4,
               a5,
               0);
    result = -[GCDSSLFragment writeTLSRecord:buffer:length:](self, "writeTLSRecord:buffer:length:", v7, a4, a5);
LABEL_8:
    self->_written += result;
    return result;
  }
  result = -[GCDAsyncSocket socket_write:buffer:length:](self->_socket, "socket_write:buffer:length:", v7, a4, a5);
  if ( result >= 1 )
    goto LABEL_8;
  return result;
}
