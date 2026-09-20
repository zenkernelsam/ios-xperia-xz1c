// -[GCDAsyncSocket doWriteTLSData] @ 0x10021e260
void __cdecl -[GCDAsyncSocket doWriteTLSData](GCDAsyncSocket *self, SEL a2)
{
  char *v3; // x0
  GCDAsyncWritePacket *currentWrite; // x8
  char *v5; // x21
  __int64 v6; // x20
  unsigned __int64 v7; // x23
  unsigned __int64 v8; // x22
  __int64 v9; // x0
  __int64 v10; // x2
  id v11; // x21
  __int64 v12; // [xsp+8h] [xbp-38h] BYREF

  v3 = -[NSData bytes](self->currentWrite->buffer, "bytes");
  currentWrite = self->currentWrite;
  v5 = &v3[currentWrite->bytesDone];
  v6 = 0;
  v7 = -[NSData length](currentWrite->buffer, "length") - currentWrite->bytesDone;
  while ( 1 )
  {
    v8 = v7 >= 0x8000 ? 0x8000LL : v7;
    v12 = 0;
    v9 = -[GCDAsyncSocket ssl_write:length:processed:](self, "ssl_write:length:processed:", v5, v8, &v12);
    if ( (_DWORD)v9 )
      break;
    v5 += v12;
    v6 += v12;
    v7 -= v12;
    if ( !v7 )
    {
      v10 = 0;
      v11 = 0;
      goto LABEL_13;
    }
  }
  if ( (_DWORD)v9 == -9803 )
  {
    v11 = 0;
    if ( (self->config & 0x20) == 0 )
      self->sslWriteCachedLength = v8;
    v10 = 1;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", v9));
    v10 = 0;
  }
LABEL_13:
  -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:](self, "doWriteWithWaiting:bytesWritten:error:", v10, v6, v11);
  objc_release(v11);
}
