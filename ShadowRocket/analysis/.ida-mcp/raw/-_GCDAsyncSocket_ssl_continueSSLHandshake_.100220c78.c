// -[GCDAsyncSocket ssl_continueSSLHandshake] @ 0x100220c78
void __cdecl -[GCDAsyncSocket ssl_continueSSLHandshake](GCDAsyncSocket *self, SEL a2)
{
  unsigned __int16 config; // w8
  char *v4; // x0
  __int64 v5; // x0
  unsigned __int16 v6; // w9
  unsigned int flags; // w8
  GCDSSLFragment *fragment; // x0
  GCDAsyncReadPacket *v9; // x0
  GCDAsyncReadPacket *v10; // x20
  unsigned int v11; // w8
  GCDAsyncReadPacket *WeakRetained; // x0
  unsigned int v13; // w8
  NSObject *v14; // x21
  NSString *v15; // x21
  NSString *v16; // x21
  unsigned __int16 v17; // w22
  NSObject *delegateQueue; // x23
  GCDAsyncReadPacket *v19; // x0
  GCDAsyncReadPacket *currentRead; // x21
  NSMutableData *v21; // x20
  GCDAsyncReadPacket *v22; // x21
  void *v23; // x0
  void *v24; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v26; // [xsp+28h] [xbp-88h]
  GCDAsyncSocket *v27; // [xsp+30h] [xbp-80h]
  _QWORD v28[4]; // [xsp+38h] [xbp-78h] BYREF
  id v29; // [xsp+58h] [xbp-58h]
  GCDAsyncSocket *v30; // [xsp+60h] [xbp-50h]
  id v31; // [xsp+68h] [xbp-48h]
  unsigned __int16 v32; // [xsp+70h] [xbp-40h]
  __int64 v33; // [xsp+78h] [xbp-38h] BYREF

  config = self->config;
  if ( (config & 0x80) != 0 )
  {
    if ( -[GCDShadowTLSParser waitHandshake](self->shadowtls, "waitHandshake") )
    {
      v4 = -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer");
      v33 = 0;
      v5 = -[GCDAsyncSocket ssl_read:length:processed:](
             self,
             "ssl_read:length:processed:",
             v4,
             self->socketFDBytesAvailable,
             &v33);
      goto LABEL_8;
    }
    config = self->config;
  }
  if ( (config & 0x20) != 0 )
    v5 = OpenSSLHandshake((__int64 *)self->opensslContext);
  else
    v5 = SSLHandshake(self->sslContext);
LABEL_8:
  self->lastSSLHandshakeError = v5;
  if ( (_DWORD)v5 == -9841 )
  {
    if ( (self->flags & 0x20000) != 0 )
    {
      -[GCDAsyncSocket ssl_shouldTrustPeer:stateIndex:](
        self,
        "ssl_shouldTrustPeer:stateIndex:",
        1,
        (unsigned int)self->stateIndex);
      return;
    }
    v9 = (GCDAsyncReadPacket *)objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("errSSLPeerAuthCompleted")));
    goto LABEL_22;
  }
  if ( (_DWORD)v5 != -9803 )
  {
    if ( !(_DWORD)v5 )
    {
      v6 = self->config;
      flags = self->flags;
      if ( (v6 & 0x80) != 0 )
      {
        if ( (flags & 0x80000) == 0 )
        {
          if ( (self->config & 0x100) != 0 )
          {
            if ( (v6 & 0x20) != 0 )
            {
              if ( !(unsigned int)sub_10035F0E4(self->opensslContext->var0) )
                goto LABEL_16;
            }
            else if ( -[GCDShadowTLSParser waitHandshake](self->shadowtls, "waitHandshake", v5) )
            {
LABEL_16:
              self->lastSSLHandshakeError = -9803;
              -[GCDShadowTLSParser startHandshake](self->shadowtls, "startHandshake");
              return;
            }
            -[GCDShadowTLSParser handshake](self->shadowtls, "handshake");
            flags = self->flags;
          }
          self->flags = flags | 0x80000;
          currentRead = self->currentRead;
          v21 = objc_retain(currentRead->buffer);
          v22 = objc_retain(currentRead);
          v23 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v21, "objectForKey:", kCFStreamSSLPeerName));
          if ( v23 )
          {
            v24 = v23;
            -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
            -[GCDAsyncSocketPreBuffer reset](self->sslPreBuffer, "reset");
            -[GCDAsyncSocket maybeStartTLS](self, "maybeStartTLS");
            objc_release(v24);
            objc_release(v21);
            v19 = v22;
            goto LABEL_34;
          }
          -[GCDAsyncSocket shadowtls_close](self, "shadowtls_close");
          objc_release(v21);
          objc_release(v22);
          v11 = self->flags;
LABEL_26:
          self->flags = v11 & 0xFFFFE7FF;
          WeakRetained = (GCDAsyncReadPacket *)objc_loadWeakRetained((id *)&self->delegate);
          v10 = WeakRetained;
          if ( WeakRetained )
          {
            v13 = self->flags;
            if ( (v13 & 0x40000) != 0 )
            {
              self->flags = v13 & 0xFFFBFFFF;
              v16 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectedHost](self, "connectedHost"));
              v17 = -[GCDAsyncSocket connectedPort](self, "connectedPort");
              delegateQueue = (NSObject *)self->delegateQueue;
              v28[0] = _NSConcreteStackBlock;
              v28[1] = 3254779904LL;
              v28[2] = sub_100220FD4;
              v28[3] = &unk_100718AF0;
              v29 = objc_retain(v10);
              v30 = self;
              v31 = v16;
              v32 = v17;
              v15 = objc_retain(v16);
              dispatch_async(delegateQueue, v28);
              objc_release(v31);
              objc_release(v29);
              goto LABEL_31;
            }
            if ( (*(_WORD *)&self->delegateFlags & 0x2000) != 0 )
            {
              v14 = (NSObject *)self->delegateQueue;
              block[0] = _NSConcreteStackBlock;
              block[1] = 3254779904LL;
              block[2] = sub_10022100C;
              block[3] = &unk_1007186A0;
              v26 = objc_retain(WeakRetained);
              v27 = self;
              dispatch_async(v14, block);
              v15 = (NSString *)v26;
LABEL_31:
              objc_release(v15);
            }
          }
          -[GCDAsyncSocket endCurrentRead](self, "endCurrentRead");
          -[GCDAsyncSocket endCurrentWrite](self, "endCurrentWrite");
          -[GCDAsyncSocket maybeDequeueRead](self, "maybeDequeueRead");
          -[GCDAsyncSocket maybeDequeueWrite](self, "maybeDequeueWrite");
          goto LABEL_33;
        }
        flags &= ~0x80000u;
      }
      v11 = flags | 0x2000;
      goto LABEL_26;
    }
    v9 = (GCDAsyncReadPacket *)objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", v5));
LABEL_22:
    v10 = v9;
    -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v9);
LABEL_33:
    v19 = v10;
LABEL_34:
    objc_release(v19);
    return;
  }
  fragment = self->fragment;
  if ( fragment )
    -[GCDSSLFragment setState:](fragment, "setState:", 3);
}
