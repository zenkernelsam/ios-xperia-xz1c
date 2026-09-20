// -[GCDAsyncSocket doWriteXTLSData] @ 0x10021def0
void __cdecl -[GCDAsyncSocket doWriteXTLSData](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncWritePacket *currentWrite; // x8
  unsigned __int64 v4; // x3
  id v5; // x22
  __int64 v6; // x2
  char *v7; // x0
  GCDAsyncWritePacket *v8; // x8
  char *v9; // x22
  unsigned __int64 v10; // x20
  unsigned __int64 v11; // x23
  __int64 v12; // x0
  signed __int64 v13; // x21
  __int64 socket4FD; // x2
  signed __int64 v15; // x0
  __int64 v16; // x0
  __int64 v17; // x2
  GCDAsyncSocket *v18; // x0
  NSUInteger v19; // x21
  GCDAsyncWritePacket *v20; // x8
  NSData *buffer; // x0
  id v22; // x0
  GCDXTLSParser *xtlsParser; // x0
  unsigned int v24; // w8
  __int64 v25; // [xsp+8h] [xbp-48h] BYREF

  currentWrite = self->currentWrite;
  if ( currentWrite->bytesLength )
  {
    if ( -[GCDXTLSParser writePaddingData](self->xtlsParser, "writePaddingData") )
    {
      if ( -[GCDXTLSParser result](self->xtlsParser, "result") == -9803 )
      {
        v4 = 0;
        v5 = 0;
        v6 = 1;
      }
      else
      {
        if ( -[GCDXTLSParser result](self->xtlsParser, "result") )
        {
          v5 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", -[GCDXTLSParser result](self->xtlsParser, "result")));
          v4 = 0;
        }
        else
        {
          v4 = 0;
          v5 = 0;
        }
        v6 = 0;
      }
    }
    else
    {
      v5 = 0;
      v6 = 0;
      v4 = self->currentWrite->bytesLength - self->currentWrite->bytesDone;
    }
    v18 = self;
  }
  else
  {
    v7 = -[NSData bytes](currentWrite->buffer, "bytes");
    v8 = self->currentWrite;
    v9 = &v7[v8->bytesDone];
    v10 = 0;
    v11 = -[NSData length](v8->buffer, "length") - v8->bytesDone;
    while ( 1 )
    {
LABEL_6:
      while ( 1 )
      {
        v12 = -[GCDXTLSParser writeBytes:length:](self->xtlsParser, "writeBytes:length:", v9, v11);
        v13 = v12;
        if ( v12 > 0 )
          break;
        v10 -= v12;
        if ( -[GCDXTLSParser result](self->xtlsParser, "result") == -9803 )
        {
          v19 = -[NSData length](self->currentWrite->buffer, "length");
          self->currentWrite->bytesLength = -[GCDXTLSParser availableBytes](self->xtlsParser, "availableBytes") + v19;
          v20 = self->currentWrite;
          buffer = v20->buffer;
          v20->buffer = 0;
          objc_release(buffer);
          goto LABEL_46;
        }
        if ( -[GCDXTLSParser result](self->xtlsParser, "result") )
        {
          v17 = -[GCDXTLSParser result](self->xtlsParser, "result");
LABEL_35:
          v22 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", v17));
LABEL_36:
          v5 = v22;
LABEL_37:
          v6 = 0;
          goto LABEL_48;
        }
        v9 -= v13;
        v11 += v13;
        if ( !v11 )
          goto LABEL_23;
      }
      if ( !-[GCDXTLSParser isDirectOut](self->xtlsParser, "isDirectOut") )
      {
        while ( v13 >= 1 )
        {
          v25 = 0;
          v16 = -[GCDAsyncSocket ssl_write:length:processed:](self, "ssl_write:length:processed:", v9, v13, &v25);
          if ( (_DWORD)v16 )
          {
            v17 = v16;
            if ( (_DWORD)v16 != -9803 )
              goto LABEL_35;
            if ( (self->config & 0x20) == 0 )
            {
              v5 = 0;
              self->sslWriteCachedLength = v13;
              goto LABEL_47;
            }
            goto LABEL_44;
          }
          v10 += v25;
          v11 -= v25;
          v13 -= v25;
          if ( !(v13 | v11) )
            break;
          v9 += v25;
          if ( !v13 )
            goto LABEL_6;
        }
LABEL_23:
        v5 = 0;
        goto LABEL_37;
      }
      socket4FD = (unsigned int)self->socket4FD;
      if ( (_DWORD)socket4FD == -1 )
      {
        socket4FD = (unsigned int)self->socket6FD;
        if ( (_DWORD)socket4FD == -1 )
          socket4FD = (unsigned int)self->socketUN;
      }
      v15 = -[GCDAsyncSocket socket_write:buffer:length:](self, "socket_write:buffer:length:", socket4FD, v9, v13);
      if ( v15 < 0 )
        break;
      self->countOfBytesSent += v15;
      v10 += v15;
      if ( v13 - v15 >= 1 )
      {
        xtlsParser = self->xtlsParser;
        goto LABEL_45;
      }
      v9 += v15;
      v11 -= v15;
      if ( !v11 )
        goto LABEL_23;
    }
    if ( (self->config & 0x10) == 0 || (v24 = *__error(), v24 > 0x39) || ((1LL << v24) & 0x200003800000000LL) == 0 )
    {
      if ( *__error() != 35 )
      {
        v22 = objc_retainAutoreleasedReturnValue(
                -[GCDAsyncSocket errorWithErrno:reason:](
                  self,
                  "errorWithErrno:reason:",
                  (unsigned int)*__error(),
                  CFSTR("Error in write() function")));
        goto LABEL_36;
      }
    }
LABEL_44:
    xtlsParser = self->xtlsParser;
LABEL_45:
    -[GCDXTLSParser setWriteOffset:](xtlsParser, "setWriteOffset:");
LABEL_46:
    v5 = 0;
LABEL_47:
    v6 = 1;
LABEL_48:
    v18 = self;
    v4 = v10;
  }
  -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:](v18, "doWriteWithWaiting:bytesWritten:error:", v6, v4, v5);
  objc_release(v5);
}
