// -[GCDAsyncSocket doReadEOF] @ 0x10021ce34
void __cdecl -[GCDAsyncSocket doReadEOF](GCDAsyncSocket *self, SEL a2)
{
  unsigned int flags; // w8
  unsigned int v4; // w8
  id v5; // x20
  int sslErrCode; // w2
  id v7; // x0
  int socket4FD; // w8
  id WeakRetained; // x0
  void *v10; // x20
  NSObject *delegateQueue; // x21
  void **v12; // [xsp+0h] [xbp-60h] BYREF
  __int64 v13; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v14)(); // [xsp+10h] [xbp-50h]
  void *v15; // [xsp+18h] [xbp-48h]
  id v16; // [xsp+20h] [xbp-40h]
  GCDAsyncSocket *v17; // [xsp+28h] [xbp-38h]
  pollfd v18; // [xsp+30h] [xbp-30h] BYREF

  flags = self->flags;
  self->flags = flags | 0x4000;
  if ( (flags & 0x2000) != 0
    && ((self->config & 0x40) == 0 || !-[GCDXTLSParser isDirectIn](self->xtlsParser, "isDirectIn")) )
  {
    -[GCDAsyncSocket flushSSLBuffers](self, "flushSSLBuffers");
  }
  v4 = self->flags;
  if ( (v4 & 0x1800) == 0 )
  {
    if ( (v4 & 0x8000) == 0 && !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
    {
      if ( (self->config & 8) == 0 )
        goto LABEL_7;
      socket4FD = self->socket4FD;
      if ( socket4FD == -1 )
      {
        socket4FD = self->socket6FD;
        if ( socket4FD == -1 )
          socket4FD = self->socketUN;
      }
      v18.fd = socket4FD;
      *(_DWORD *)&v18.events = 4;
      poll(&v18, 1u, 0);
      if ( (v18.revents & 4) == 0 )
        goto LABEL_7;
      self->flags |= 0x8000u;
      WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
      v10 = WeakRetained;
      delegateQueue = (NSObject *)self->delegateQueue;
      if ( delegateQueue && (*(_WORD *)&self->delegateFlags & 0x800) != 0 )
      {
        v12 = _NSConcreteStackBlock;
        v13 = 3254779904LL;
        v14 = sub_10021D010;
        v15 = &unk_1007186A0;
        v16 = objc_retain(WeakRetained);
        v17 = self;
        dispatch_async(delegateQueue, &v12);
        objc_release(v16);
      }
      objc_release(v10);
    }
    -[GCDAsyncSocket suspendReadSource](self, "suspendReadSource", v12, v13, v14, v15);
    return;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", 4294957490LL));
  if ( !v5 )
  {
LABEL_7:
    sslErrCode = self->sslErrCode;
    if ( sslErrCode != -9805 && sslErrCode )
      v7 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:"));
    else
      v7 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectionClosedError](self, "connectionClosedError"));
    v5 = v7;
  }
  -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v5);
  objc_release(v5);
}
