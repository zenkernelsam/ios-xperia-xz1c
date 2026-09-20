// -[GCDSSLFragment writeTLSRecord:buffer:length:] @ 0x100236adc
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDSSLFragment writeTLSRecord:buffer:length:](
        GCDSSLFragment *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5)
{
  const char *v5; // x21
  __int64 v6; // x20
  int v8; // w0
  _BOOL4 v9; // w8
  int step; // w9
  __int64 v11; // x10
  bool v12; // zf
  __int64 v13; // x9
  unsigned int v14; // w22
  unsigned int v15; // w23
  const char *v16; // x8
  unsigned __int64 fragWritten; // x21
  unsigned __int64 v18; // x24
  unsigned int v19; // w9
  unsigned __int8 **v20; // x10
  signed __int64 result; // x0
  unsigned __int8 v22; // w8
  unsigned __int8 *v23; // [xsp+8h] [xbp-68h] BYREF
  unsigned __int64 v24; // [xsp+10h] [xbp-60h]

  v5 = a4;
  v6 = *(_QWORD *)&a3;
  if ( self->_fragToWrite )
  {
    v8 = self->_fragToWrite - self->_fragWritten;
    v9 = 0;
    if ( self->_type == 1 )
      v5 = &a4[self->_offset - (unsigned __int16)v8];
  }
  else
  {
    if ( self->_type == 1 )
      v5 = &a4[self->_offset];
    v8 = -[GCDSSLFragment generateSegmentWithLength:](self, "generateSegmentWithLength:", (unsigned __int16)a5);
    v9 = self->_fragToWrite == 0;
  }
  step = self->_step;
  if ( (unsigned __int16)(5 - step) >= (unsigned int)(unsigned __int16)v8 )
    v11 = (unsigned __int16)v8;
  else
    v11 = (unsigned __int16)(5 - step);
  v12 = step == 5;
  if ( step == 5 )
    v13 = 0;
  else
    v13 = v11;
  if ( v12 )
    v14 = 0;
  else
    v14 = v11;
  v15 = v8 - v14;
  if ( v9 )
    *(_WORD *)&self->_tls_header[3] = bswap32(v15) >> 16;
  v16 = &v5[v13];
  fragWritten = self->_fragWritten;
  if ( fragWritten > 4 )
  {
    v19 = 0;
    v18 = 0;
  }
  else
  {
    v18 = 5 - fragWritten;
    v23 = &self->_tls_header[fragWritten];
    v24 = 5 - fragWritten;
    v19 = 1;
  }
  v20 = &(&v23)[2 * v19];
  *v20 = (unsigned __int8 *)v16;
  v20[1] = (unsigned __int8 *)(unsigned __int16)(v8 - v14);
  result = -[GCDAsyncSocket socket_writev:iovec:iovcnt:](
             self->_socket,
             "socket_writev:iovec:iovcnt:",
             v6,
             &v23,
             v19 + 1);
  if ( result <= 0 )
  {
    self->_fragToWrite = v15;
    return result;
  }
  if ( result == v18 + (unsigned __int16)v15 )
  {
    *(_DWORD *)&self->_fragToWrite = 0;
    if ( self->_step == 5 )
    {
      if ( (unsigned int)fragWritten <= 4 )
        result -= v24;
      return result;
    }
    goto LABEL_29;
  }
  self->_fragToWrite = v15;
  self->_fragWritten = result;
  if ( v14 )
  {
    if ( result <= (unsigned __int64)v14 )
    {
      v22 = self->_step + result;
      goto LABEL_35;
    }
LABEL_29:
    v22 = 5;
LABEL_35:
    self->_step = v22;
    return result;
  }
  if ( (unsigned int)fragWritten <= 4 )
  {
    if ( result >= v24 )
      result -= v24;
    else
      return 0;
  }
  return result;
}
