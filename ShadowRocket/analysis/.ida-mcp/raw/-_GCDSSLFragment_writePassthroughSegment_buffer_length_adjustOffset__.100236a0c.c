// -[GCDSSLFragment writePassthroughSegment:buffer:length:adjustOffset:] @ 0x100236a0c
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDSSLFragment writePassthroughSegment:buffer:length:adjustOffset:](
        GCDSSLFragment *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5,
        bool a6)
{
  const char *v6; // x21
  __int64 v7; // x22
  unsigned __int16 v9; // w20
  signed __int64 result; // x0
  unsigned __int16 v11; // w8

  v6 = a4;
  v7 = *(_QWORD *)&a3;
  if ( self->_fragToWrite )
  {
    v9 = self->_fragToWrite - self->_fragWritten;
    if ( a6 )
      v6 = &a4[self->_offset - v9];
  }
  else
  {
    if ( a6 )
      v6 = &a4[self->_offset];
    v9 = -[GCDSSLFragment generateSegmentWithLength:](self, "generateSegmentWithLength:", (unsigned __int16)a5);
  }
  result = -[GCDAsyncSocket socket_write:buffer:length:](self->_socket, "socket_write:buffer:length:", v7, v6, v9);
  if ( result <= 0 )
  {
    self->_fragToWrite = v9;
  }
  else
  {
    if ( result == v9 )
    {
      v9 = 0;
      v11 = 0;
      self->_offset = 0;
    }
    else
    {
      v11 = result;
    }
    self->_fragToWrite = v9;
    self->_fragWritten = v11;
    self->_written += result;
  }
  return result;
}
