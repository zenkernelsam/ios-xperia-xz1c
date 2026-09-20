// -[GCDAsyncSocket maybeStartTLS] @ 0x10021ec28
void __cdecl -[GCDAsyncSocket maybeStartTLS](GCDAsyncSocket *self, SEL a2)
{
  __int64 v2; // x19
  __int64 v3; // x20
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v6; // x23
  __int64 v7; // x24
  __int64 v8; // x29
  __int64 v9; // x30
  unsigned __int16 config; // w23
  GCDAsyncReadPacket *v12; // x19
  NSMutableData *v13; // x21
  NSMutableData *v14; // x22
  void *v15; // x0
  void *v16; // x22
  unsigned int v17; // w0
  unsigned __int16 v18; // w8
  void *v19; // x0
  void *v20; // x23
  __int64 v21; // [xsp+8h] [xbp-38h]
  __int64 v22; // [xsp+10h] [xbp-30h]
  __int64 v23; // [xsp+18h] [xbp-28h]
  __int64 v24; // [xsp+20h] [xbp-20h]
  __int64 v25; // [xsp+28h] [xbp-18h]
  __int64 v26; // [xsp+38h] [xbp-8h]

  if ( (~self->flags & 0x1800) == 0 )
  {
    v21 = v6;
    v22 = v5;
    v23 = v4;
    v24 = v3;
    v25 = v2;
    v26 = v9;
    config = self->config;
    v12 = objc_retain(self->currentRead);
    v13 = (NSMutableData *)objc_retain(__NSDictionary0__);
    if ( v12 )
    {
      v14 = objc_retain(v12->buffer);
      objc_release(v13);
      v13 = v14;
    }
    v15 = objc_retainAutoreleasedReturnValue(
            -[NSMutableData objectForKey:](
              v13,
              "objectForKey:",
              CFSTR("GCDAsyncSocketUseOpenSSLForTLS"),
              v7,
              v21,
              v22,
              v23,
              v24,
              v25,
              v8,
              v26));
    v16 = v15;
    if ( v15 )
    {
      v17 = (unsigned int)objc_msgSend(v15, "boolValue");
      v18 = self->config;
      if ( v17 )
      {
        self->config = v18 | 0x20;
LABEL_16:
        -[GCDAsyncSocket openssl_startTLS](self, "openssl_startTLS");
LABEL_18:
        objc_release(v16);
        objc_release(v13);
        objc_release(v12);
        return;
      }
      self->config = v18 & 0xFFDF;
    }
    else if ( (config & 0x20) != 0 )
    {
      goto LABEL_16;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v13, "objectForKey:", CFSTR("GCDAsyncSocketXTLSVersion")));
    if ( v19 )
    {
      v20 = v19;
    }
    else
    {
      v20 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v13, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSVersion")));
      if ( !v20 )
        goto LABEL_17;
    }
    if ( (unsigned int)objc_msgSend(v20, "intValue") )
    {
      self->config |= 0x20u;
      objc_release(v20);
      goto LABEL_16;
    }
LABEL_17:
    objc_release(v20);
    -[GCDAsyncSocket shadowtls_close](self, "shadowtls_close");
    -[GCDAsyncSocket ssl_startTLS](self, "ssl_startTLS");
    goto LABEL_18;
  }
}
