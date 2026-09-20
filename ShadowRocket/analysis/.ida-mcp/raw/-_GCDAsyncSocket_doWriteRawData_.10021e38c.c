// -[GCDAsyncSocket doWriteRawData] @ 0x10021e38c
void __cdecl -[GCDAsyncSocket doWriteRawData](GCDAsyncSocket *self, SEL a2)
{
  __int64 socket4FD; // x20
  char *v4; // x21
  GCDAsyncWritePacket *currentWrite; // x8
  unsigned __int64 bytesDone; // x22
  char *v7; // x4
  void *shadowtls; // x0
  signed __int64 v9; // x0
  signed __int64 v10; // x3
  id v11; // x20
  __int64 v12; // x2
  unsigned int v13; // w8

  socket4FD = (unsigned int)self->socket4FD;
  if ( (_DWORD)socket4FD == -1 )
  {
    socket4FD = (unsigned int)self->socket6FD;
    if ( (_DWORD)socket4FD == -1 )
      socket4FD = (unsigned int)self->socketUN;
  }
  v4 = -[NSData bytes](self->currentWrite->buffer, "bytes");
  currentWrite = self->currentWrite;
  bytesDone = currentWrite->bytesDone;
  v7 = (char *)-[NSData length](currentWrite->buffer, "length") - bytesDone;
  if ( (self->config & 0x100) != 0 )
  {
    shadowtls = self->shadowtls;
  }
  else
  {
    shadowtls = self->fragment;
    if ( !shadowtls )
    {
      v9 = -[GCDAsyncSocket socket_write:buffer:length:](
             self,
             "socket_write:buffer:length:",
             socket4FD,
             &v4[bytesDone],
             v7);
      goto LABEL_9;
    }
  }
  v9 = (signed __int64)objc_msgSend(shadowtls, "write:buffer:length:", socket4FD, &v4[bytesDone], v7);
LABEL_9:
  v10 = v9;
  if ( v9 < 0 )
  {
    if ( (self->config & 0x10) != 0 && (v13 = *__error(), v13 <= 0x39) && ((1LL << v13) & 0x200003800000000LL) != 0
      || *__error() == 35 )
    {
      v10 = 0;
      v11 = 0;
      v12 = 1;
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(
              -[GCDAsyncSocket errorWithErrno:reason:](
                self,
                "errorWithErrno:reason:",
                (unsigned int)*__error(),
                CFSTR("Error in write() function")));
      v10 = 0;
      v12 = 0;
    }
  }
  else
  {
    v11 = 0;
    v12 = 0;
    self->countOfBytesSent += v9;
  }
  -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:](
    self,
    "doWriteWithWaiting:bytesWritten:error:",
    v12,
    v10,
    v11);
  objc_release(v11);
}
