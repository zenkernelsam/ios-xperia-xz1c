// -[GCDAsyncSocket openssl_startTLS] @ 0x10021ede0
void __cdecl -[GCDAsyncSocket openssl_startTLS](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x0
  GCDAsyncReadPacket *v4; // x19
  NSMutableData *v5; // x0
  NSMutableData *v6; // x20
  void *v7; // x0
  void *v8; // x22
  void *v9; // x23
  id v10; // x23
  void *v11; // x22
  void *v12; // x25
  __int64 v13; // x24
  id v14; // x25
  int v15; // w24
  const __CFString *v16; // x2
  id v17; // x22
  void *v18; // x22
  void *v19; // x22
  void *v20; // x23
  void *v21; // x24
  void *v22; // x24
  __int64 v23; // x2
  __int64 v24; // x3
  __int64 v25; // x4
  __int64 v26; // x5
  __int64 v27; // x6
  __int64 v28; // x7
  void *v29; // x24
  const __CFString *v30; // x2
  id v31; // x24
  void *v32; // x23
  OpenSSLContext *opensslContext; // x24
  void *v34; // x25
  void *v35; // x24
  GCDXTLSParser *v36; // x0
  GCDXTLSParser *xtlsParser; // x8
  void *v38; // x25
  char *v39; // x25
  NSMutableString *v40; // x24
  char *i; // x26
  void *v42; // x27
  const char *v43; // x0
  const __CFString *v44; // x2
  void *v45; // x24
  const __CFString *v46; // x2
  id v47; // x25
  id v48; // x23
  void *v49; // x25
  GCDSSLFragment *v50; // x0
  GCDSSLFragment *fragment; // x8
  GCDSSLFragment *v52; // x0
  __int128 v53; // [xsp+0h] [xbp-60h]
  __int128 v54; // [xsp+10h] [xbp-50h]
  __int128 v55; // [xsp+20h] [xbp-40h]
  __int128 v56; // [xsp+30h] [xbp-30h]
  __int64 v57; // [xsp+40h] [xbp-20h]
  __int64 v58; // [xsp+48h] [xbp-18h]

  v3 = objc_retain(self->currentRead);
  v4 = v3;
  if ( v3 )
  {
    v5 = objc_retain(v3->buffer);
    v6 = v5;
    if ( (self->flags & 0x80000) != 0 )
    {
      OpenSSLReset(&self->opensslContext->var0);
      v11 = 0;
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLIsServer));
      v8 = v7;
      if ( v7 )
        v9 = objc_msgSend(v7, "boolValue");
      else
        v9 = 0;
      v12 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLShareContext")));
      objc_release(v8);
      if ( v12 )
        v13 = (__int64)objc_msgSend(v12, "boolValue");
      else
        v13 = 1;
      v11 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketTLSProfile")));
      objc_release(v12);
      if ( (unsigned int)objc_msgSend(v11, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class"))
        && objc_msgSend(v11, "length") )
      {
        v14 = objc_retain(v11);
      }
      else
      {
        v14 = 0;
      }
      self->opensslContext = (OpenSSLContext *)OpenSSLCreateContextWithProfile(v9, v13, v14);
      objc_release(v14);
    }
    OpenSSLSetConnection((__int64)self->opensslContext, (__int64)self);
    if ( (self->config & 0x80) != 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", kCFStreamSSLPeerName));
      objc_release(v11);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSPeerName")));
      objc_release(v11);
      if ( v10 )
      {
        self->config |= 0x80u;
        v15 = 1;
        goto LABEL_22;
      }
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", kCFStreamSSLPeerName));
    }
    v15 = 0;
LABEL_22:
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class")) )
    {
      if ( (unsigned int)SSL_set_tlsext_idna_sni((__int64)self->opensslContext->var0, v10) )
      {
        v16 = CFSTR("Error in SSLSetPeerDomainName");
LABEL_27:
        v17 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v16));
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v17);
LABEL_28:
        objc_release(v17);
LABEL_29:
        objc_release(v6);
        goto LABEL_30;
      }
    }
    else if ( v10 )
    {
      v16 = CFSTR("Invalid value for kCFStreamSSLPeerName.");
      goto LABEL_27;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketUseOCSPStapling")));
    objc_release(v10);
    if ( v18 && (unsigned int)objc_msgSend(v18, "boolValue") )
      sub_10035F33C(self->opensslContext->var0, 1);
    if ( v15 )
    {
      -[GCDAsyncSocket ssl_shadowtls_handshake](self, "ssl_shadowtls_handshake");
      v10 = v18;
      goto LABEL_29;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", kCFStreamSSLCertificates));
    objc_release(v18);
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class"))
      && (unsigned __int64)objc_msgSend(v10, "count") >= 2
      && (unsigned int)OpenSSLSetCertificates(&self->opensslContext->var0) )
    {
      v16 = CFSTR("Error in SSL_use_certificate_ASN1");
      goto LABEL_27;
    }
    v19 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketRealityPublicKey")));
    objc_release(v10);
    if ( (unsigned int)objc_msgSend(v19, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class"))
      && objc_msgSend(v19, "length") == (void *)32 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketRealityShortID")));
      v21 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketRealityVersionID")));
      OpenSSLEnableReality(
        self->opensslContext,
        objc_msgSend(objc_retainAutorelease(v19), "bytes"),
        objc_msgSend(objc_retainAutorelease(v21), "UTF8String"),
        objc_msgSend(v20, "unsignedLongLongValue"));
      objc_release(v21);
      objc_release(v20);
    }
    v22 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLPinSHA256")));
    objc_release(v19);
    if ( (unsigned int)objc_msgSend(v22, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class"))
      && objc_msgSend(v22, "length") )
    {
      OpenSSLSetPinSHA256(
        (__int64)self->opensslContext,
        objc_msgSend(objc_retainAutorelease(v22), "bytes"),
        (__int64)objc_msgSend(v22, "length"));
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfig")));
    objc_release(v22);
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class"))
      && objc_msgSend(v10, "length") )
    {
      OpenSSLEnableECH(
        &self->opensslContext->var0,
        (__int64)objc_msgSend(objc_retainAutorelease(v10), "bytes"),
        (__int64)objc_msgSend(v10, "length"));
    }
    v17 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLALPNProtocols")));
    if ( (unsigned int)objc_msgSend(v17, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class"))
      && objc_msgSend(v17, "count") )
    {
      if ( !(unsigned int)OpenSSLSetALPNProtocols(
                            &self->opensslContext->var0,
                            v17,
                            v23,
                            v24,
                            v25,
                            v26,
                            v27,
                            v28,
                            v53,
                            v54,
                            v55,
                            v56,
                            v57,
                            v58) )
      {
LABEL_52:
        if ( self->opensslContext->var10 )
        {
          v29 = v10;
        }
        else
        {
          v29 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
          objc_release(v10);
          if ( v29 )
            objc_msgSend(v29, "boolValue");
          OpenSSLSetVerifyMode(&self->opensslContext->var0);
        }
        v32 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLPeerNameOff")));
        objc_release(v29);
        if ( (unsigned int)objc_msgSend(v32, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class"))
          && (unsigned int)objc_msgSend(v32, "boolValue") )
        {
          opensslContext = self->opensslContext;
          objc_msgSend(v32, "intValue");
          OpenSSLSetPeerDomainNameOff(opensslContext);
        }
        v34 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketUseSessionReused")));
        objc_release(v32);
        if ( (unsigned int)objc_msgSend(v34, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class"))
          && (unsigned int)objc_msgSend(v34, "boolValue") )
        {
          OpenSSLReuseSession((__int64 *)self->opensslContext);
        }
        v35 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketXTLSVersion")));
        objc_release(v34);
        if ( (unsigned int)objc_msgSend(v35, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class"))
          && (unsigned int)objc_msgSend(v35, "intValue") )
        {
          self->config |= 0x40u;
          v36 = -[GCDXTLSParser initWithSocket:version:](
                  objc_alloc(&OBJC_CLASS___GCDXTLSParser),
                  "initWithSocket:version:",
                  self,
                  (unsigned __int8)objc_msgSend(v35, "intValue"));
          xtlsParser = self->xtlsParser;
          self->xtlsParser = v36;
          objc_release(xtlsParser);
          v38 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketXTLSReadOffset")));
          objc_release(v35);
          if ( v38 )
            -[GCDXTLSParser setReadOffset:](self->xtlsParser, "setReadOffset:", objc_msgSend(v38, "intValue"));
          v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketXTLSWriteOffset")));
          objc_release(v38);
          if ( v10 )
          {
            -[GCDXTLSParser setWriteOffset:](self->xtlsParser, "setWriteOffset:", objc_msgSend(v10, "intValue"));
LABEL_84:
            objc_release(v10);
            goto LABEL_87;
          }
          goto LABEL_87;
        }
        v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLCipherSuites")));
        objc_release(v35);
        if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class")) )
        {
          v10 = objc_retain(v10);
          v39 = (char *)objc_msgSend(v10, "count");
          v40 = +[NSMutableString new](&OBJC_CLASS___NSMutableString, "new");
          if ( v39 )
          {
            for ( i = 0; i != v39; ++i )
            {
              v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndex:", i));
              if ( (unsigned int)objc_msgSend(v42, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class")) )
                v43 = (const char *)objc_msgSend(objc_retainAutorelease(v42), "UTF8String");
              else
                v43 = -[GCDAsyncSocket cipherNameForNumber:](
                        self,
                        "cipherNameForNumber:",
                        (unsigned __int16)objc_msgSend(v42, "unsignedIntValue"));
              if ( i )
                v44 = CFSTR(":%s");
              else
                v44 = CFSTR("%s");
              -[NSMutableString appendFormat:](v40, "appendFormat:", v44, v43);
              objc_release(v42);
            }
          }
          if ( !(unsigned int)sub_10035E018(
                                self->opensslContext->var0,
                                -[NSMutableString UTF8String](objc_retainAutorelease(v40), "UTF8String")) )
          {
            v47 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("Error in SSL_set_ciphersuites")));
            -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v47);
            objc_release(v47);
            objc_release(v40);
            objc_release(v10);
            goto LABEL_28;
          }
          objc_release(v40);
          objc_release(v10);
          goto LABEL_84;
        }
        if ( !v10 )
        {
LABEL_87:
          v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLProtocolVersionMin")));
          if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
          {
            if ( (unsigned int)OpenSSLSetProtocolVersionMin(
                                 &self->opensslContext->var0,
                                 (unsigned __int16)objc_msgSend(v10, "intValue")) )
            {
              v30 = CFSTR("Error in SSL_set_min_proto_version");
              goto LABEL_56;
            }
          }
          else if ( v10 )
          {
            v30 = CFSTR("Invalid value for GCDAsyncSocketSSLProtocolVersionMin.");
            goto LABEL_56;
          }
          v45 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLProtocolVersionMax")));
          objc_release(v10);
          if ( (unsigned int)objc_msgSend(v45, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
          {
            if ( (unsigned int)OpenSSLSetProtocolVersionMin(
                                 &self->opensslContext->var0,
                                 (unsigned __int16)objc_msgSend(v45, "intValue")) )
            {
              v46 = CFSTR("Error in SSL_set_min_proto_version");
LABEL_98:
              v48 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v46));
              -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v48);
              objc_release(v48);
              v10 = v45;
              goto LABEL_28;
            }
          }
          else if ( v45 )
          {
            v46 = CFSTR("Invalid value for GCDAsyncSocketSSLProtocolVersionMax.");
            goto LABEL_98;
          }
          v49 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLCurvesList")));
          objc_release(v45);
          if ( (unsigned int)objc_msgSend(v49, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class")) )
            sub_10035F544(self->opensslContext->var0, objc_msgSend(objc_retainAutorelease(v49), "UTF8String"));
          v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v6, "objectForKey:", CFSTR("GCDAsyncSocketSSLFragment")));
          objc_release(v49);
          if ( (unsigned int)objc_msgSend(
                               v10,
                               "isKindOfClass:",
                               +[NSDictionary class](&OBJC_CLASS___NSDictionary, "class"))
            && objc_msgSend(v10, "count") )
          {
            v50 = -[GCDSSLFragment initWithDict:socket:queue:](
                    objc_alloc(&OBJC_CLASS___GCDSSLFragment),
                    "initWithDict:socket:queue:",
                    v10,
                    self,
                    self->socketQueue);
            fragment = self->fragment;
            self->fragment = v50;
            objc_release(fragment);
          }
          v52 = self->fragment;
          if ( v52 )
            -[GCDSSLFragment setType:](v52, "setType:", 1);
          -[GCDAsyncSocket ssl_startHandshake](self, "ssl_startHandshake");
          goto LABEL_28;
        }
        v30 = CFSTR("Invalid value for GCDAsyncSocketSSLCipherSuites.");
LABEL_56:
        v31 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v30));
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v31);
        objc_release(v31);
        goto LABEL_28;
      }
    }
    else if ( !v17 )
    {
      goto LABEL_52;
    }
    v30 = CFSTR("Invalid value for SSL_set_alpn_protos.");
    goto LABEL_56;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("Logic error")));
  -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v10);
LABEL_30:
  objc_release(v10);
  objc_release(v4);
}
