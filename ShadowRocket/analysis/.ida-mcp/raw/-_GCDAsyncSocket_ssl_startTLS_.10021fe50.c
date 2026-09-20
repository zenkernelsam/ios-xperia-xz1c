// -[GCDAsyncSocket ssl_startTLS] @ 0x10021fe50
void __cdecl -[GCDAsyncSocket ssl_startTLS](GCDAsyncSocket *self, SEL a2)
{
  GCDAsyncReadPacket *v3; // x0
  GCDAsyncReadPacket *v4; // x19
  NSMutableData *v5; // x20
  void *v6; // x23
  unsigned int v7; // w22
  SSLContext *v8; // x0
  const __CFString *v9; // x2
  id v10; // x22
  void *v11; // x23
  unsigned int v12; // w24
  void *v13; // x0
  int v14; // w27
  const __CFString *v15; // x2
  id v16; // x23
  void *v17; // x0
  void *v18; // x23
  id v19; // x23
  const __CFString *v20; // x2
  id v21; // x22
  void *v22; // x22
  unsigned int v23; // w24
  void *v24; // x23
  unsigned __int8 v25; // w24
  SSLProtocol v26; // w0
  SSLProtocol v27; // w0
  size_t v28; // x24
  const SSLCipherSuite *v29; // x25
  __int64 i; // x26
  void *v31; // x27
  id v32; // x23
  void *v33; // x0
  void *v34; // x0
  void *v35; // x0
  void *v36; // x0
  void *v37; // x0
  void *v38; // x23
  GCDXTLSParser *v39; // x0
  GCDXTLSParser *xtlsParser; // x8
  void *v41; // x22
  GCDSSLFragment *v42; // x0
  GCDSSLFragment *fragment; // x8
  GCDSSLFragment *v44; // x0
  __int64 v45; // [xsp+0h] [xbp-60h] BYREF

  v3 = objc_retain(self->currentRead);
  v4 = v3;
  if ( v3 )
  {
    v5 = objc_retain(v3->buffer);
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLIsServer));
    v7 = (unsigned int)objc_msgSend(v6, "boolValue");
    objc_release(v6);
    v8 = SSLCreateContext(kCFAllocatorDefault, (SSLProtocolSide)(v7 ^ 1), kSSLStreamType);
    self->sslContext = v8;
    if ( !v8 )
    {
      v9 = CFSTR("Error in SSLCreateContext");
      goto LABEL_9;
    }
    if ( SSLSetIOFuncs(v8, (SSLReadFunc)sub_100220918, (SSLWriteFunc)sub_100220924) )
    {
      v9 = CFSTR("Error in SSLSetIOFuncs");
LABEL_9:
      v10 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v9));
      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v10);
LABEL_10:
      objc_release(v10);
      goto LABEL_11;
    }
    if ( SSLSetConnection(self->sslContext, self) )
    {
      v9 = CFSTR("Error in SSLSetConnection");
      goto LABEL_9;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketManuallyEvaluateTrust")));
    v12 = (unsigned int)objc_msgSend(v11, "boolValue");
    objc_release(v11);
    if ( v12 )
    {
      if ( v7 )
      {
        v9 = CFSTR("Manual trust validation is not supported for server sockets");
        goto LABEL_9;
      }
      if ( SSLSetSessionOption(self->sslContext, kSSLSessionOptionBreakOnServerAuth, 1u) )
      {
        v9 = CFSTR("Error in SSLSetSessionOption");
        goto LABEL_9;
      }
    }
    if ( (self->config & 0x80) != 0
      || (v13 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketShadowTLSPeerName")))) == 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLPeerName));
      v14 = 0;
    }
    else
    {
      v10 = v13;
      self->config |= 0x80u;
      v14 = 1;
    }
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class")) )
    {
      if ( (unsigned int)SSLSetPeerDomainNameIDNA(self->sslContext, v10) )
      {
        v15 = CFSTR("Error in SSLSetPeerDomainName");
LABEL_26:
        v16 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v15));
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v16);
        v17 = v16;
LABEL_27:
        objc_release(v17);
        goto LABEL_10;
      }
    }
    else if ( v10 )
    {
      v15 = CFSTR("Invalid value for kCFStreamSSLPeerName.");
      goto LABEL_26;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLPeerID")));
    objc_release(v10);
    if ( (unsigned int)objc_msgSend(v18, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class")) )
    {
      v10 = objc_retain(v18);
      if ( SSLSetPeerID(
             self->sslContext,
             objc_msgSend(objc_retainAutorelease(v10), "bytes"),
             (size_t)objc_msgSend(v10, "length")) )
      {
        v19 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("Error in SSLSetPeerID")));
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v19);
        objc_release(v19);
LABEL_31:
        v17 = v10;
        goto LABEL_27;
      }
      objc_release(v10);
    }
    else if ( v18 )
    {
      v20 = CFSTR("Invalid value for GCDAsyncSocketSSLPeerID.");
LABEL_34:
      v21 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", v20));
      -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v21);
      objc_release(v21);
LABEL_38:
      v10 = v18;
      goto LABEL_10;
    }
    if ( v14 )
    {
      -[GCDAsyncSocket ssl_shadowtls_handshake](self, "ssl_shadowtls_handshake");
      goto LABEL_38;
    }
    v22 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
    v23 = (unsigned int)objc_msgSend(v22, "boolValue");
    objc_release(v22);
    if ( v23 )
    {
      self->flags |= 0x20000u;
      if ( SSLSetSessionOption(self->sslContext, kSSLSessionOptionBreakOnServerAuth, 1u) )
      {
        v20 = CFSTR("Error in SSLSetSessionOption");
        goto LABEL_34;
      }
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLCertificates));
    objc_release(v18);
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class")) )
    {
      if ( objc_msgSend(v10, "count") )
      {
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "firstObject"));
        v25 = (unsigned __int8)objc_msgSend(v24, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class"));
        objc_release(v24);
        if ( (v25 & 1) == 0 )
        {
          if ( SSLSetCertificate(self->sslContext, (CFArrayRef)v10) )
          {
            v15 = CFSTR("Error in SSLSetCertificate");
            goto LABEL_26;
          }
        }
      }
    }
    else if ( v10 )
    {
      v15 = CFSTR("Invalid value for kCFStreamSSLCertificates.");
      goto LABEL_26;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLProtocolVersionMin")));
    objc_release(v10);
    if ( (unsigned int)objc_msgSend(v18, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
    {
      v26 = (unsigned int)objc_msgSend(v18, "intValue");
      if ( v26 && SSLSetProtocolVersionMin(self->sslContext, v26) )
      {
        v20 = CFSTR("Error in SSLSetProtocolVersionMin");
        goto LABEL_34;
      }
    }
    else if ( v18 )
    {
      v20 = CFSTR("Invalid value for GCDAsyncSocketSSLProtocolVersionMin.");
      goto LABEL_34;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLProtocolVersionMax")));
    objc_release(v18);
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
    {
      v27 = (unsigned int)objc_msgSend(v10, "intValue");
      if ( v27 && SSLSetProtocolVersionMax(self->sslContext, v27) )
      {
        v15 = CFSTR("Error in SSLSetProtocolVersionMax");
        goto LABEL_26;
      }
    }
    else if ( v10 )
    {
      v15 = CFSTR("Invalid value for GCDAsyncSocketSSLProtocolVersionMax.");
      goto LABEL_26;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLSessionOptionFalseStart")));
    objc_release(v10);
    if ( (unsigned int)objc_msgSend(v18, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
    {
      if ( SSLSetSessionOption(self->sslContext, kSSLSessionOptionFalseStart, (Boolean)objc_msgSend(v18, "boolValue")) )
      {
        v20 = CFSTR("Error in SSLSetSessionOption (kSSLSessionOptionFalseStart)");
        goto LABEL_34;
      }
    }
    else if ( v18 )
    {
      v20 = CFSTR("Invalid value for GCDAsyncSocketSSLSessionOptionFalseStart.");
      goto LABEL_34;
    }
    v10 = objc_retainAutoreleasedReturnValue(
            -[NSMutableData objectForKey:](
              v5,
              "objectForKey:",
              CFSTR("GCDAsyncSocketSSLSessionOptionSendOneByteRecord")));
    objc_release(v18);
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
    {
      if ( SSLSetSessionOption(
             self->sslContext,
             kSSLSessionOptionSendOneByteRecord,
             (Boolean)objc_msgSend(v10, "boolValue")) )
      {
        v15 = CFSTR("Error in SSLSetSessionOption (kSSLSessionOptionSendOneByteRecord)");
        goto LABEL_26;
      }
    }
    else if ( v10 )
    {
      v15 = CFSTR("Invalid value for GCDAsyncSocketSSLSessionOptionSendOneByteRecord.");
      goto LABEL_26;
    }
    v18 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLCipherSuites")));
    objc_release(v10);
    if ( (unsigned int)objc_msgSend(v18, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class")) )
    {
      v10 = objc_retain(v18);
      v28 = (size_t)objc_msgSend(v10, "count");
      v29 = (const SSLCipherSuite *)((char *)&v45 - ((2 * v28 + 15) & 0xFFFFFFFFFFFFFFF0LL));
      if ( v28 )
      {
        for ( i = 0; i != v28; ++i )
        {
          v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndex:", i));
          v29[i] = (unsigned __int16)objc_msgSend(v31, "unsignedIntValue");
          objc_release(v31);
        }
      }
      if ( SSLSetEnabledCiphers(self->sslContext, v29, v28) )
      {
        v32 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("Error in SSLSetEnabledCiphers")));
        -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v32);
        objc_release(v32);
        goto LABEL_31;
      }
      objc_release(v10);
    }
    else if ( v18 )
    {
      v20 = CFSTR("Invalid value for GCDAsyncSocketSSLCipherSuites.");
      goto LABEL_34;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLAllowsAnyRoot));
    objc_release(v18);
    if ( v10 )
    {
      v15 = CFSTR("Security option unavailable - kCFStreamSSLAllowsAnyRoot");
      goto LABEL_26;
    }
    v33 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLAllowsExpiredRoots));
    if ( v33 )
    {
      v10 = v33;
      v15 = CFSTR("Security option unavailable - kCFStreamSSLAllowsExpiredRoots");
      goto LABEL_26;
    }
    v34 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLValidatesCertificateChain));
    if ( v34 )
    {
      v10 = v34;
      v15 = CFSTR("Security option unavailable - kCFStreamSSLValidatesCertificateChain");
      goto LABEL_26;
    }
    v35 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLAllowsExpiredCertificates));
    if ( v35 )
    {
      v10 = v35;
      v15 = CFSTR("Security option unavailable - kCFStreamSSLAllowsExpiredCertificates");
      goto LABEL_26;
    }
    v36 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", kCFStreamSSLLevel));
    if ( v36 )
    {
      v10 = v36;
      v15 = CFSTR("Security option unavailable - kCFStreamSSLLevel");
      goto LABEL_26;
    }
    if ( !(unsigned int)sub_10051E77C(2, 11, 0, 0) )
    {
LABEL_95:
      v37 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketXTLSVersion")));
      v38 = v37;
      if ( v37 && (unsigned int)objc_msgSend(v37, "intValue") )
      {
        self->config |= 0x40u;
        v39 = -[GCDXTLSParser initWithSocket:version:](
                objc_alloc(&OBJC_CLASS___GCDXTLSParser),
                "initWithSocket:version:",
                self,
                (unsigned __int8)objc_msgSend(v38, "intValue"));
        xtlsParser = self->xtlsParser;
        self->xtlsParser = v39;
        objc_release(xtlsParser);
        v41 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketXTLSReadOffset")));
        objc_release(v38);
        if ( v41 )
          -[GCDXTLSParser setReadOffset:](self->xtlsParser, "setReadOffset:", objc_msgSend(v41, "intValue"));
        v38 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketXTLSWriteOffset")));
        objc_release(v41);
        if ( v38 )
          -[GCDXTLSParser setWriteOffset:](self->xtlsParser, "setWriteOffset:", objc_msgSend(v38, "intValue"));
      }
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLFragment")));
      objc_release(v38);
      if ( v10
        && (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSDictionary class](&OBJC_CLASS___NSDictionary, "class"))
        && objc_msgSend(v10, "count") )
      {
        v42 = -[GCDSSLFragment initWithDict:socket:queue:](
                objc_alloc(&OBJC_CLASS___GCDSSLFragment),
                "initWithDict:socket:queue:",
                v10,
                self,
                self->socketQueue);
        fragment = self->fragment;
        self->fragment = v42;
        objc_release(fragment);
      }
      v44 = self->fragment;
      if ( v44 )
        -[GCDSSLFragment setType:](v44, "setType:", 2);
      -[GCDAsyncSocket ssl_startHandshake](self, "ssl_startHandshake");
      goto LABEL_10;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableData objectForKey:](v5, "objectForKey:", CFSTR("GCDAsyncSocketSSLALPNProtocols")));
    if ( (unsigned int)objc_msgSend(v10, "isKindOfClass:", +[NSArray class](&OBJC_CLASS___NSArray, "class"))
      && objc_msgSend(v10, "count") )
    {
      if ( !SSLSetALPNProtocols(self->sslContext, (CFArrayRef)v10) )
      {
LABEL_94:
        objc_release(v10);
        goto LABEL_95;
      }
    }
    else if ( !v10 )
    {
      goto LABEL_94;
    }
    v15 = CFSTR("Invalid value for GCDAsyncSocketSSLALPNProtocols.");
    goto LABEL_26;
  }
  v5 = (NSMutableData *)objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket otherError:](self, "otherError:", CFSTR("Logic error")));
  -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v5);
LABEL_11:
  objc_release(v5);
  objc_release(v4);
}
