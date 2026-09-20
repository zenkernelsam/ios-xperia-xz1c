// -[GCDAsyncSocket sslWriteWithBuffer:length:] @ 0x10021fc20
int __cdecl -[GCDAsyncSocket sslWriteWithBuffer:length:](
        GCDAsyncSocket *self,
        SEL a2,
        const void *a3,
        unsigned __int64 *a4)
{
  unsigned int flags; // w8
  int v7; // w21
  unsigned __int64 v10; // x4
  __int64 socket4FD; // x2
  void *shadowtls; // x0
  unsigned __int64 v13; // x0
  unsigned int v14; // w8
  GCDSSLFragment *fragment; // x0
  unsigned int v16; // w8
  GCDSSLFragment *v17; // x0
  GCDSSLFragment *v18; // x0

  flags = self->flags;
  if ( (flags & 0x100000) != 0 )
    return 0;
  if ( (flags & 0x80) == 0 )
  {
    -[GCDAsyncSocket resumeWriteSource](self, "resumeWriteSource", a3);
LABEL_4:
    *a4 = 0;
    return -9803;
  }
  if ( (self->config & 0x40) != 0
    && !-[GCDXTLSParser preWriteBytes:length:](self->xtlsParser, "preWriteBytes:length:", a3, *a4) )
  {
    goto LABEL_4;
  }
  v10 = *a4;
  socket4FD = (unsigned int)self->socket4FD;
  if ( (_DWORD)socket4FD == -1 )
  {
    socket4FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket4FD == -1 )
      socket4FD = (unsigned int)self->socketUN;
  }
  if ( (self->config & 0x100) != 0 )
  {
    shadowtls = self->shadowtls;
LABEL_19:
    v13 = (unsigned __int64)objc_msgSend(shadowtls, "write:buffer:length:", socket4FD, a3, v10);
    if ( (v13 & 0x8000000000000000LL) != 0 )
      goto LABEL_15;
LABEL_20:
    if ( v13 )
    {
      self->countOfBytesSent += v13;
      if ( v13 == *a4 )
        v7 = 0;
      else
        v7 = -9803;
    }
    else
    {
      self->flags &= ~0x80u;
      v7 = -9803;
    }
    goto LABEL_29;
  }
  shadowtls = self->fragment;
  if ( shadowtls )
    goto LABEL_19;
  v13 = -[GCDAsyncSocket socket_write:buffer:length:](self, "socket_write:buffer:length:", socket4FD, a3, v10);
  if ( (v13 & 0x8000000000000000LL) == 0 )
    goto LABEL_20;
LABEL_15:
  if ( (self->config & 0x10) != 0 && (v14 = *__error(), v14 <= 0x39) && ((1LL << v14) & 0x200003800000000LL) != 0
    || *__error() == 35 )
  {
    v7 = -9803;
  }
  else
  {
    self->socketErrCode = *__error();
    v7 = -9806;
  }
  v13 = 0;
  self->flags &= ~0x80u;
LABEL_29:
  *a4 = v13;
  fragment = self->fragment;
  if ( fragment )
  {
    v16 = -[GCDSSLFragment isTLSHandshake](fragment, "isTLSHandshake");
    v17 = self->fragment;
    if ( v16 )
    {
      if ( !-[GCDSSLFragment tlsHandshakeIsFinished:](v17, "tlsHandshakeIsFinished:", a4) )
        return v7;
    }
    else if ( !-[GCDSSLFragment isCompleted](v17, "isCompleted") )
    {
      return v7;
    }
    v18 = self->fragment;
    self->fragment = 0;
    objc_release(v18);
  }
  return v7;
}
