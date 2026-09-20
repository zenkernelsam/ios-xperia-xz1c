// -[DLWQuicSocket doReadData] @ 0x1000440ac
void __cdecl -[DLWQuicSocket doReadData](DLWQuicSocket *self, SEL a2)
{
  unsigned int flags; // w8
  unsigned __int64 socketFDBytesAvailable; // x21
  unsigned int v5; // w20
  char *v6; // x25
  int v7; // w27
  _BOOL4 v8; // w24
  unsigned int v9; // w8
  _BOOL4 v10; // w23
  unsigned int v11; // w28
  size_t v12; // x20
  char *v13; // x21
  int socket4FD; // w22
  unsigned __int64 v15; // x0
  unsigned __int64 v16; // x8
  int v17; // w8
  unsigned __int64 v18; // x8
  bool v19; // cf
  bool v20; // cc
  __int64 v21; // x26
  DLWMkcpObfs *obfs; // x0
  unsigned __int64 v23; // x8
  __int64 v24; // x0
  NSString *v25; // x26
  __int64 v26; // [xsp+10h] [xbp-60h] BYREF
  id v27; // [xsp+18h] [xbp-58h] BYREF

  flags = self->flags;
  if ( (flags & 0x400) != 0 || (flags & 8) == 0 && self->currentRead )
  {
    socketFDBytesAvailable = self->socketFDBytesAvailable;
    if ( !socketFDBytesAvailable && !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
    {
      -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
      return;
    }
    if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
    {
      v27 = 0;
      v5 = -[DLWQuicSocket doReadFromPreBufferWithError:](self, "doReadFromPreBufferWithError:", &v27);
      v6 = (char *)objc_retain(v27);
      if ( v5 )
      {
        -[DLWQuicSocket completeCurrentRead](self, "completeCurrentRead");
        v7 = 1;
        goto LABEL_13;
      }
    }
    else
    {
      v6 = 0;
    }
    v7 = 0;
LABEL_13:
    v8 = 0;
    v9 = self->flags;
    v10 = (v9 & 0x4000) == 0 && socketFDBytesAvailable == 0;
    v11 = (self->flags & 0x4000) >> 14;
    if ( (v7 & 1) == 0 && !v6 )
    {
      if ( !socketFDBytesAvailable || (v9 & 0x4000) != 0 )
      {
        if ( (v9 & 0x4000) == 0 )
        {
LABEL_57:
          -[DLWQuicSocket flushEgress](self, "flushEgress");
          if ( v7 )
          {
            -[DLWQuicSocket maybeDequeueRead](self, "maybeDequeueRead");
          }
          else if ( v10 )
          {
            -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
          }
          return;
        }
LABEL_25:
        -[DLWQuicSocket doReadEOF](self, "doReadEOF");
        return;
      }
      v12 = self->socketFDBytesAvailable;
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->readBuffer, "ensureCapacityForWrite:", v12);
      v13 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
      v26 = 0;
      socket4FD = self->socket4FD;
      if ( socket4FD == -1 )
        socket4FD = self->socket6FD;
      LOBYTE(v11) = 0;
      if ( !v10 )
      {
        while ( 1 )
        {
          if ( !self->socketFDBytesAvailable )
          {
            v8 = 0;
            v6 = 0;
            goto LABEL_54;
          }
          v15 = recv(socket4FD, v13, v12, 0);
          if ( (v15 & 0x8000000000000000LL) != 0 )
          {
            v17 = *__error();
            v8 = v17 == 35;
            if ( v17 == 35 )
              v6 = 0;
            else
              v6 = (char *)objc_retainAutoreleasedReturnValue(
                             -[DLWQuicSocket errorWithErrno:reason:](
                               self,
                               "errorWithErrno:reason:",
                               (unsigned int)*__error(),
                               CFSTR("Error in recv() function")));
            self->socketFDBytesAvailable = 0;
          }
          else
          {
            v6 = (char *)v15;
            if ( v15 )
            {
              if ( v15 >= v12 )
              {
                v18 = self->socketFDBytesAvailable;
                v19 = v18 >= v15;
                v20 = v18 > v15;
                v16 = v18 - v15;
                v8 = !v20;
                if ( !v19 )
                  v16 = 0;
              }
              else
              {
                v16 = 0;
                v8 = 1;
              }
              self->socketFDBytesAvailable = v16;
              v21 = ngtcp2_system_timestamp(v15);
              obfs = self->obfs;
              if ( obfs )
                v23 = -[DLWMkcpObfs size](obfs, "size");
              else
                v23 = 0;
              if ( (unsigned __int64)v6 > v23
                && (v24 = ngtcp2_conn_read_pkt_versioned(self->conn, &self->path, 1, &v26, &v13[v23], &v6[-v23], v21),
                    (_DWORD)v24) )
              {
                if ( (_DWORD)v24 == -222 )
                {
                  -[DLWQuicSocket reconnect](self, "reconnect");
                  return;
                }
                v25 = objc_retainAutoreleasedReturnValue(
                        +[NSString stringWithFormat:](
                          &OBJC_CLASS___NSString,
                          "stringWithFormat:",
                          CFSTR("ngtcp2_conn_read_pkt => %s"),
                          ngtcp2_strerror(v24)));
                v6 = (char *)objc_retainAutoreleasedReturnValue(-[DLWQuicSocket otherError:](self, "otherError:", v25));
                objc_release(v25);
              }
              else
              {
                v6 = 0;
              }
            }
            else
            {
              v8 = 0;
              self->socketFDBytesAvailable = 0;
              LOBYTE(v11) = 1;
            }
          }
          if ( v6 || v8 )
            goto LABEL_54;
        }
      }
      v6 = 0;
      v8 = 1;
    }
LABEL_54:
    if ( v6 )
    {
      -[DLWQuicSocket closeWithError:](self, "closeWithError:", v6);
      objc_release(v6);
      return;
    }
    v10 = v8;
    if ( (v11 & 1) == 0 )
      goto LABEL_57;
    goto LABEL_25;
  }
  if ( self->socketFDBytesAvailable )
    -[DLWQuicSocket suspendReadSource](self, "suspendReadSource");
}
