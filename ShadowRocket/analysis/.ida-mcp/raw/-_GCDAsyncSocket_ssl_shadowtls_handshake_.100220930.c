// -[GCDAsyncSocket ssl_shadowtls_handshake] @ 0x100220930
void __cdecl -[GCDAsyncSocket ssl_shadowtls_handshake](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x19
  NSMutableData *v4; // x21
  void *v5; // x22
  void *v6; // x23
  __int64 v7; // x24
  __CFString *v8; // x25
  GCDShadowTLSParser *v9; // x0
  const __CFString *v10; // x3
  GCDShadowTLSParser *v11; // x0
  GCDShadowTLSParser *shadowtls; // x8
  _BOOL4 v13; // w24
  __int64 v14; // x2
  __int64 v15; // x3
  __int64 v16; // x4
  __int64 v17; // x5
  __int64 v18; // x6
  __int64 v19; // x7
  __int128 v20; // [xsp+0h] [xbp-40h]
  __int128 v21; // [xsp+10h] [xbp-30h]
  __int128 v22; // [xsp+20h] [xbp-20h]
  __int128 v23; // [xsp+30h] [xbp-10h]
  __int64 vars0; // [xsp+40h] [xbp+0h]
  __int64 _48; // [xsp+48h] [xbp+8h]

  v3 = objc_retain(self->currentRead);
  v4 = objc_retain(v3->buffer);
  v5 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v4, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSVersion")));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v4, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSALPNProtocols")));
  if ( v5 && (v7 = (unsigned __int8)objc_msgSend(v5, "intValue"), (unsigned int)v7 >= 2) )
  {
    self->config |= 0x100u;
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v4, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSPassword")));
    v9 = objc_alloc(&OBJC_CLASS___GCDShadowTLSParser);
    if ( v8 )
      v10 = v8;
    else
      v10 = &stru_100735290;
    v11 = -[GCDShadowTLSParser initWithSocket:password:version:](v9, "initWithSocket:password:version:", self, v10, v7);
    shadowtls = self->shadowtls;
    self->shadowtls = v11;
    objc_release(shadowtls);
    objc_release(v8);
    v13 = v7 == 3;
  }
  else
  {
    v13 = 0;
  }
  if ( (self->config & 0x20) != 0 )
  {
    if ( (unsigned int)objc_msgSend(v6, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class"))
      && objc_msgSend(v6, "count") )
    {
      OpenSSLSetALPNProtocols(
        &self->opensslContext->var0,
        v6,
        v14,
        v15,
        v16,
        v17,
        v18,
        v19,
        v20,
        v21,
        v22,
        v23,
        vars0,
        _48);
    }
    if ( (self->config & 0x100) == 0 )
      sub_1003679EC(self->opensslContext->var0, 771);
    if ( v13 )
      sub_10035F570(self->opensslContext->var0, sub_100220B6C);
    OpenSSLSetVerifyMode(&self->opensslContext->var0);
    sub_10035D08C(self->opensslContext->var0, 128);
    OpenSSLReuseSession((__int64 *)self->opensslContext);
  }
  else
  {
    if ( (unsigned int)sub_10051E77C(2, 11, 0, 0) )
    {
      if ( (unsigned int)objc_msgSend(v6, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class"))
        && objc_msgSend(v6, "count") )
      {
        SSLSetALPNProtocols(self->sslContext, (CFArrayRef)v6);
      }
      SSLSetSessionTicketsEnabled(self->sslContext, 1u);
    }
    SSLSetSessionOption(self->sslContext, kSSLSessionOptionFalseStart, 0);
  }
  -[GCDAsyncSocket ssl_startHandshake](self, "ssl_startHandshake");
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
}
