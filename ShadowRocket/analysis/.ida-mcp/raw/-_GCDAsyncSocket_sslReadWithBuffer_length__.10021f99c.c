// -[GCDAsyncSocket sslReadWithBuffer:length:] @ 0x10021f99c
int __cdecl -[GCDAsyncSocket sslReadWithBuffer:length:](GCDAsyncSocket *self, SEL a2, void *a3, unsigned __int64 *a4)
{
  size_t socketFDBytesAvailable; // x23
  int v8; // w26
  unsigned __int64 v9; // x25
  unsigned __int64 v10; // x0
  size_t v11; // x22
  _BOOL4 v12; // w24
  signed __int64 v13; // x0
  __int64 socket4FD; // x24
  int v15; // w26
  char *v16; // x1
  ssize_t v17; // x23
  unsigned __int64 v18; // x8
  int v19; // w23
  unsigned __int64 v20; // x9
  bool v21; // cf
  unsigned __int64 v22; // x8
  unsigned __int64 v24; // [xsp+8h] [xbp-48h] BYREF

  socketFDBytesAvailable = self->socketFDBytesAvailable;
  if ( socketFDBytesAvailable )
    goto LABEL_2;
  if ( (self->config & 0x100) != 0 )
  {
    v13 = -[GCDShadowTLSParser hasBytesToRead](self->shadowtls, "hasBytesToRead");
    if ( v13 )
    {
      socketFDBytesAvailable = v13;
LABEL_2:
      v8 = 0;
      goto LABEL_3;
    }
  }
  if ( !-[GCDAsyncSocketPreBuffer availableBytes](self->sslPreBuffer, "availableBytes") )
  {
    -[GCDAsyncSocket resumeReadSource](self, "resumeReadSource");
    *a4 = 0;
    return -9803;
  }
  socketFDBytesAvailable = 0;
  v8 = 1;
LABEL_3:
  v9 = *a4;
  v10 = -[GCDAsyncSocketPreBuffer availableBytes](self->sslPreBuffer, "availableBytes");
  if ( v10 )
  {
    if ( v10 >= v9 )
      v11 = v9;
    else
      v11 = v10;
    memcpy(a3, -[GCDAsyncSocketPreBuffer readBuffer](self->sslPreBuffer, "readBuffer"), v11);
    -[GCDAsyncSocketPreBuffer didRead:](self->sslPreBuffer, "didRead:", v11);
    v9 -= v11;
    v12 = v9 == 0;
  }
  else
  {
    v12 = 0;
    v11 = 0;
  }
  if ( ((v8 | v12) & 1) != 0 )
    goto LABEL_40;
  socket4FD = (unsigned int)self->socket4FD;
  if ( (_DWORD)socket4FD == -1 )
  {
    socket4FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket4FD == -1 )
      socket4FD = (unsigned int)self->socketUN;
  }
  if ( socketFDBytesAvailable >= 0x4100 )
    socketFDBytesAvailable = 16640;
  if ( socketFDBytesAvailable > v9 && (self->config & 0x40) != 0 )
  {
    -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
      self->sslPreBuffer,
      "ensureCapacityForWrite:",
      socketFDBytesAvailable);
    v16 = -[GCDAsyncSocketPreBuffer writeBuffer](self->sslPreBuffer, "writeBuffer");
    v15 = 1;
  }
  else
  {
    v15 = 0;
    v16 = (char *)a3 + v11;
    socketFDBytesAvailable = v9;
  }
  v24 = self->socketFDBytesAvailable;
  if ( (self->config & 0x100) != 0 )
  {
    v17 = -[GCDShadowTLSParser read:buffer:length:processed:](
            self->shadowtls,
            "read:buffer:length:processed:",
            socket4FD,
            v16,
            socketFDBytesAvailable,
            &v24);
    if ( (v17 & 0x8000000000000000LL) == 0 )
      goto LABEL_26;
  }
  else
  {
    v17 = read(socket4FD, v16, socketFDBytesAvailable);
    v24 = v17 & ~(v17 >> 63);
    if ( (v17 & 0x8000000000000000LL) == 0 )
    {
LABEL_26:
      v18 = v24;
      if ( !(v17 | v24) )
      {
        v12 = 0;
        self->socketFDBytesAvailable = 0;
        v19 = -9806;
        goto LABEL_44;
      }
      self->countOfBytesReceived += v17;
      v20 = self->socketFDBytesAvailable;
      v21 = v20 >= v18;
      v22 = v20 - v18;
      if ( !v21 )
        v22 = 0;
      self->socketFDBytesAvailable = v22;
      if ( v17 )
      {
        if ( v15 )
        {
          -[GCDAsyncSocketPreBuffer didWrite:](self->sslPreBuffer, "didWrite:", v17);
          if ( v9 < v17 )
            v17 = v9;
          memcpy((char *)a3 + v11, -[GCDAsyncSocketPreBuffer readBuffer](self->sslPreBuffer, "readBuffer"), v17);
          -[GCDAsyncSocketPreBuffer didRead:](self->sslPreBuffer, "didRead:", v17);
        }
        v11 += v17;
        v9 -= v17;
      }
      v12 = v9 == 0;
LABEL_40:
      v19 = -9803;
      goto LABEL_44;
    }
  }
  if ( *__error() == 35 )
  {
    v19 = -9803;
  }
  else
  {
    self->socketErrCode = *__error();
    v19 = -9806;
  }
  v12 = 0;
  self->socketFDBytesAvailable = 0;
LABEL_44:
  if ( (self->config & 0x40) != 0 )
    -[GCDXTLSParser preReadBytes:length:](self->xtlsParser, "preReadBytes:length:", a3, v11);
  *a4 = v11;
  if ( v12 )
    return 0;
  else
    return v19;
}
