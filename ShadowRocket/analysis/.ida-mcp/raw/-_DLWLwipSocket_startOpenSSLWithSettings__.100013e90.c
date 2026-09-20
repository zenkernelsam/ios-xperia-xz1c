// -[DLWLwipSocket startOpenSSLWithSettings:] @ 0x100013e90
void __cdecl -[DLWLwipSocket startOpenSSLWithSettings:](DLWLwipSocket *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x24
  void *v6; // x22
  void *v7; // x21
  __int64 v8; // x25
  void *v9; // x24
  __int64 v10; // x0
  id v11; // x21
  OpenSSLContext *v12; // x0
  void *v13; // x22
  __int64 v14; // x0
  const __CFString *v15; // x3
  id v16; // x0
  void *v17; // x23
  void *v18; // x24
  __int64 v19; // x0
  void *v20; // x25
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x2
  __int64 v24; // x3
  __int64 v25; // x4
  __int64 v26; // x5
  __int64 v27; // x6
  __int64 v28; // x7
  void *v29; // x24
  id v30; // x22
  void *v31; // x22
  __int64 v32; // x0
  OpenSSLContext *opensslContext; // x23
  void *v34; // x23
  __int64 v35; // x0
  __int64 v36; // x0
  __int64 v37; // x0
  void *v38; // x23
  __int64 v39; // x0
  __int64 v40; // x0
  id v41; // x22
  __int64 v42; // x0
  void *v43; // x23
  id v44; // x24
  void *v45; // x0
  void *v46; // x25
  __int64 v47; // x21
  void *i; // x20
  void *v49; // x27
  __int64 v50; // x0
  void *v51; // x0
  id v52; // x27
  id v53; // x22
  __int128 v54; // [xsp+0h] [xbp-130h]
  id v55; // [xsp+0h] [xbp-130h]
  DLWLwipSocket *v56; // [xsp+8h] [xbp-128h]
  __int128 v57; // [xsp+10h] [xbp-120h] BYREF
  __int128 v58; // [xsp+20h] [xbp-110h]
  __int128 v59; // [xsp+30h] [xbp-100h]
  __int128 v60; // [xsp+40h] [xbp-F0h]
  _BYTE v61[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", kCFStreamSSLIsServer));
  if ( (objc_opt_respondsToSelector(v5, "boolValue") & 1) != 0 )
    v6 = objc_msgSend(v5, "boolValue");
  else
    v6 = 0;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLShareContext")));
  objc_release(v5);
  if ( v7 && (objc_opt_respondsToSelector(v7, "boolValue") & 1) != 0 )
    v8 = (__int64)objc_msgSend(v7, "boolValue");
  else
    v8 = 1;
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKey:", CFSTR("GCDAsyncSocketTLSProfile")));
  objc_release(v7);
  v10 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v9, v10) & 1) != 0 && objc_msgSend(v9, "length") )
    v11 = objc_retain(v9);
  else
    v11 = 0;
  v12 = (OpenSSLContext *)OpenSSLCreateContextWithProfile(v6, v8, v11);
  self->opensslContext = v12;
  OpenSSLSetConnection((__int64)v12, (__int64)self);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", kCFStreamSSLPeerName));
  objc_release(v9);
  v14 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v13, v14) & 1) != 0 )
  {
    if ( (unsigned int)SSL_set_tlsext_idna_sni((__int64)self->opensslContext->var0, v13) )
    {
LABEL_14:
      v15 = CFSTR("invalid TLS peer name");
LABEL_15:
      v16 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket errorWithCode:message:](self, "errorWithCode:message:", 10, v15));
LABEL_16:
      v17 = v16;
      -[DLWLwipSocket closeWithError:](self, "closeWithError:", v16);
      objc_release(v17);
      goto LABEL_31;
    }
  }
  else if ( v13 )
  {
    goto LABEL_14;
  }
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", kCFStreamSSLCertificates));
  objc_release(v13);
  v19 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v18, v19) & 1) == 0 || !objc_msgSend(v18, "count") )
  {
    if ( !v18 )
      goto LABEL_21;
LABEL_30:
    v30 = objc_retainAutoreleasedReturnValue(
            -[DLWLwipSocket errorWithCode:message:](
              self,
              "errorWithCode:message:",
              10,
              CFSTR("invalid TLS certificates")));
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", v30);
    objc_release(v30);
    v13 = v18;
    goto LABEL_31;
  }
  if ( (unsigned int)OpenSSLSetCertificates(&self->opensslContext->var0) )
    goto LABEL_30;
LABEL_21:
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLPinSHA256")));
  objc_release(v18);
  v21 = objc_opt_class(&OBJC_CLASS___NSData);
  if ( (objc_opt_isKindOfClass(v20, v21) & 1) != 0 && objc_msgSend(v20, "length") )
    OpenSSLSetPinSHA256(
      (__int64)self->opensslContext,
      objc_msgSend(objc_retainAutorelease(v20), "bytes"),
      (__int64)objc_msgSend(v20, "length"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLALPNProtocols")));
  objc_release(v20);
  v22 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v13, v22) & 1) != 0 && objc_msgSend(v13, "count") )
  {
    if ( !(unsigned int)OpenSSLSetALPNProtocols(
                          &self->opensslContext->var0,
                          v13,
                          v23,
                          v24,
                          v25,
                          v26,
                          v27,
                          v28,
                          v54,
                          v57,
                          v58,
                          v59,
                          v60,
                          *((__int64 *)&v60 + 1)) )
      goto LABEL_27;
LABEL_33:
    v15 = CFSTR("invalid TLS ALPN protocols");
    goto LABEL_15;
  }
  if ( v13 )
    goto LABEL_33;
LABEL_27:
  if ( self->opensslContext->var10 )
  {
    v29 = v13;
  }
  else
  {
    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
    objc_release(v13);
    if ( (objc_opt_respondsToSelector(v29, "boolValue") & 1) != 0 )
      objc_msgSend(v29, "boolValue");
    OpenSSLSetVerifyMode(&self->opensslContext->var0);
  }
  v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLPeerNameOff")));
  objc_release(v29);
  v32 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v31, v32) & 1) != 0 )
  {
    opensslContext = self->opensslContext;
    objc_msgSend(v31, "intValue");
    OpenSSLSetPeerDomainNameOff(opensslContext);
  }
  v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketUseSessionReused")));
  objc_release(v31);
  v35 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v34, v35) & 1) != 0 && (unsigned int)objc_msgSend(v34, "boolValue") )
    OpenSSLReuseSession((__int64 *)self->opensslContext);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLProtocolVersionMin")));
  objc_release(v34);
  v36 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v13, v36) & 1) != 0 )
  {
    v37 = OpenSSLSetProtocolVersionMin(&self->opensslContext->var0, (unsigned __int16)objc_msgSend(v13, "intValue"));
    if ( (_DWORD)v37 )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", v37));
      goto LABEL_16;
    }
  }
  v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLProtocolVersionMax")));
  objc_release(v13);
  v39 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v38, v39) & 1) != 0
    && (v40 = OpenSSLSetProtocolVersionMax(&self->opensslContext->var0, (unsigned __int16)objc_msgSend(v38, "intValue")),
        (_DWORD)v40) )
  {
    v41 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", v40));
    -[DLWLwipSocket closeWithError:](self, "closeWithError:", v41);
    objc_release(v41);
    v13 = v38;
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLCipherSuites")));
    objc_release(v38);
    v42 = objc_opt_class(&OBJC_CLASS___NSArray);
    if ( (objc_opt_isKindOfClass(v13, v42) & 1) != 0 )
    {
      v55 = v11;
      v56 = self;
      v43 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
      v57 = 0u;
      v58 = 0u;
      v59 = 0u;
      v60 = 0u;
      v44 = objc_retain(v13);
      v45 = objc_msgSend(v44, "countByEnumeratingWithState:objects:count:", &v57, v61, 16);
      if ( v45 )
      {
        v46 = v45;
        v47 = *(_QWORD *)v58;
        do
        {
          for ( i = 0; i != v46; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v58 != v47 )
              objc_enumerationMutation(v44);
            v49 = *(void **)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)i);
            v50 = objc_opt_class(&OBJC_CLASS___NSString);
            if ( (objc_opt_isKindOfClass(v49, v50) & 1) != 0 )
              v51 = v49;
            else
              v51 = 0;
            v52 = objc_retain(v51);
            if ( objc_msgSend(v52, "length") )
            {
              if ( objc_msgSend(v43, "length") )
                objc_msgSend(v43, "appendString:", CFSTR(":"));
              objc_msgSend(v43, "appendString:", v52);
            }
            objc_release(v52);
          }
          v46 = objc_msgSend(v44, "countByEnumeratingWithState:objects:count:", &v57, v61, 16);
        }
        while ( v46 );
      }
      objc_release(v44);
      self = v56;
      if ( objc_msgSend(v43, "length")
        && (unsigned int)sub_10035E018(
                           v56->opensslContext->var0,
                           objc_msgSend(objc_retainAutorelease(v43), "UTF8String")) != 1 )
      {
        v53 = objc_retainAutoreleasedReturnValue(
                -[DLWLwipSocket errorWithCode:message:](
                  v56,
                  "errorWithCode:message:",
                  10,
                  CFSTR("invalid TLS cipher suites")));
        -[DLWLwipSocket closeWithError:](v56, "closeWithError:", v53);
        objc_release(v53);
        objc_release(v43);
        v13 = v44;
        v11 = v55;
        goto LABEL_31;
      }
      objc_release(v43);
      v11 = v55;
    }
    self->flags |= 0x80u;
    -[DLWLwipSocket continueTLSHandshake](self, "continueTLSHandshake");
  }
LABEL_31:
  objc_release(v11);
  objc_release(v13);
  objc_release(v4);
}
