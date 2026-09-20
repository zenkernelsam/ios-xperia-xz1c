// -[GCDSSLFragment write:buffer:length:] @ 0x100236d8c
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDSSLFragment write:buffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5)
{
  const char *v5; // x21
  __int64 v6; // x20
  int type; // w8
  __int16 v9; // w9
  unsigned __int16 index; // w10
  int v11; // w22
  unsigned __int16 v12; // w8
  int step; // w8
  __int64 v14; // x9
  unsigned int v15; // w23
  __int64 v16; // x8
  const char *v17; // x8
  unsigned __int64 fragWritten; // x21
  unsigned __int64 v19; // x24
  unsigned int v20; // w9
  unsigned __int8 **v21; // x10
  unsigned __int8 v22; // w8
  signed __int64 result; // x0
  unsigned __int8 *v24; // [xsp+8h] [xbp-68h] BYREF
  unsigned __int64 v25; // [xsp+10h] [xbp-60h]

  v5 = a4;
  v6 = *(_QWORD *)&a3;
  type = self->_type;
  if ( !type )
    return -[GCDSSLFragment writeRawBuffer:buffer:length:](
             self,
             "writeRawBuffer:buffer:length:",
             *(_QWORD *)&a3,
             a4,
             a5);
  if ( self->_length == self->_written )
  {
    if ( self->_config.packets.end == 1 )
    {
      v9 = *(_WORD *)a4;
      self->_tls_header[2] = a4[2];
      *(_WORD *)self->_tls_header = v9;
    }
    index = self->_index + 1;
    self->_index = index;
    self->_length = a5;
    *(_DWORD *)&self->_offset = 0;
  }
  else
  {
    index = self->_index;
  }
  if ( self->_config.packets.start > (unsigned int)index || self->_config.packets.end < (unsigned int)index )
  {
    result = -[GCDAsyncSocket socket_write:buffer:length:](
               self->_socket,
               "socket_write:buffer:length:",
               *(_QWORD *)&a3,
               a4);
    if ( result < 1 )
      return result;
    goto LABEL_11;
  }
  if ( self->_fragToWrite )
  {
    v11 = self->_fragToWrite - self->_fragWritten;
    if ( type == 1 )
      v5 = &a4[self->_offset - (unsigned __int16)v11];
    if ( self->_config.packets.start )
      goto LABEL_17;
  }
  else
  {
    if ( type == 1 )
      v5 = &a4[self->_offset];
    v11 = -[GCDSSLFragment generateSegmentWithLength:](self, "generateSegmentWithLength:", (unsigned __int16)a5);
    if ( self->_config.packets.start )
    {
LABEL_17:
      result = -[GCDAsyncSocket socket_write:buffer:length:](
                 self->_socket,
                 "socket_write:buffer:length:",
                 v6,
                 v5,
                 (unsigned __int16)v11);
      if ( result > 0 )
      {
        if ( result == (unsigned __int16)v11 )
        {
          LOWORD(v11) = 0;
          v12 = 0;
          self->_offset = 0;
        }
        else
        {
          v12 = result;
        }
        self->_fragToWrite = v11;
        self->_fragWritten = v12;
        goto LABEL_11;
      }
LABEL_44:
      self->_fragToWrite = v11;
      return result;
    }
  }
  step = self->_step;
  if ( (unsigned __int16)(5 - step) >= (unsigned int)(unsigned __int16)v11 )
    v14 = (unsigned __int16)v11;
  else
    v14 = (unsigned __int16)(5 - step);
  if ( step == 5 )
    v15 = 0;
  else
    v15 = v14;
  if ( step == 5 )
    v16 = 0;
  else
    v16 = v14;
  v11 -= v15;
  if ( !self->_fragToWrite )
    *(_WORD *)&self->_tls_header[3] = bswap32(v11) >> 16;
  v17 = &v5[v16];
  fragWritten = self->_fragWritten;
  if ( fragWritten > 4 )
  {
    v20 = 0;
    v19 = 0;
  }
  else
  {
    v19 = 5 - fragWritten;
    v24 = &self->_tls_header[fragWritten];
    v25 = 5 - fragWritten;
    v20 = 1;
  }
  v21 = &(&v24)[2 * v20];
  *v21 = (unsigned __int8 *)v17;
  v21[1] = (unsigned __int8 *)(unsigned __int16)v11;
  result = -[GCDAsyncSocket socket_writev:iovec:iovcnt:](
             self->_socket,
             "socket_writev:iovec:iovcnt:",
             v6,
             &v24,
             v20 + 1);
  if ( result <= 0 )
    goto LABEL_44;
  if ( result == v19 + (unsigned __int16)v11 )
  {
    *(_DWORD *)&self->_fragToWrite = 0;
    if ( self->_step == 5 )
    {
      if ( (unsigned int)fragWritten <= 4 )
        result -= v25;
      goto LABEL_11;
    }
  }
  else
  {
    self->_fragToWrite = v11;
    self->_fragWritten = result;
    if ( !v15 )
    {
      if ( (unsigned int)fragWritten <= 4 )
      {
        if ( result >= v25 )
          result -= v25;
        else
          result = 0;
      }
      goto LABEL_11;
    }
    if ( result <= (unsigned __int64)v15 )
    {
      v22 = self->_step + result;
      goto LABEL_53;
    }
  }
  v22 = 5;
LABEL_53:
  self->_step = v22;
LABEL_11:
  self->_written += result;
  return result;
}
