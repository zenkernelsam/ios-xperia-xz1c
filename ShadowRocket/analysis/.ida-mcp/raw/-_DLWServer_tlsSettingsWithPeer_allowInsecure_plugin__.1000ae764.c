// -[DLWServer tlsSettingsWithPeer:allowInsecure:plugin:] @ 0x1000ae764
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWServer tlsSettingsWithPeer:allowInsecure:plugin:](DLWServer *self, SEL a2, id a3, bool a4, bool a5)
{
  _BOOL4 v5; // w24
  _BOOL8 v6; // x26
  id v8; // x20
  id v9; // x19
  DLWLogger *v10; // x21
  NSString *v11; // x22
  NSMutableDictionary *v12; // x21
  NSString *v13; // x22
  NSString *v14; // x24
  unsigned int v15; // w25
  NSString *v16; // x24
  NSNumber *v17; // x24
  NSString *v18; // x24
  unsigned int v19; // w25
  NSDictionary *v20; // x25
  __CFString *v21; // x24
  int v22; // w28
  NSString *v23; // x24
  NSNumber *v24; // x24
  id v25; // x0
  void *v26; // x24
  id v27; // x25
  NSNumber *v28; // x27
  id v29; // x0
  void *v30; // x25
  NSNumber *v31; // x26
  NSDictionary *v32; // x27
  id v33; // x26
  NSDictionary *v34; // x27
  __CFString *v35; // x28
  const __CFString *v36; // x2
  NSNumber *v37; // x27
  NSNumber *v38; // x26
  id v39; // x26
  _QWORD *v40; // x2
  NSString *v41; // x27
  unsigned int v42; // w28
  void *v43; // x0
  NSString *v44; // x27
  void *v45; // x28
  NSArray *v46; // x27
  DLWDNSContext *v47; // x27
  id v48; // x23
  void *v49; // x27
  void *v50; // x27
  NSNumber *v51; // x27
  const __CFString *v52; // x3
  NSMutableDictionary *v53; // x0
  id v54; // x2
  id v55; // x27
  DLWDNSContext *v56; // x28
  id v57; // x27
  void *v58; // x28
  void *v59; // x28
  NSNumber *v60; // x28
  NSString *v61; // x27
  NSUInteger v62; // x28
  _QWORD v64[2]; // [xsp+28h] [xbp-78h] BYREF
  _QWORD v65[2]; // [xsp+38h] [xbp-68h] BYREF

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer certs](self, "certs"));
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("backend <%@> start tls peer => %@ insecure => %d auth => %lu"),
      v11,
      v8,
      v6,
      objc_msgSend(v9, "count"));
    objc_release(v11);
    objc_release(v10);
  }
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSMutableDictionary dictionaryWithCapacity:](
            &OBJC_CLASS___NSMutableDictionary,
            "dictionaryWithCapacity:",
            8));
  -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v8, CFSTR("GCDAsyncSocketSSLSNI"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer tlsProfile](self, "tlsProfile"));
  if ( -[NSString length](v13, "length") )
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v13, CFSTR("GCDAsyncSocketTLSProfile"));
  if ( !v5 )
  {
    if ( objc_msgSend(v8, "caseInsensitiveCompare:", CFSTR("off"))
      && objc_msgSend(v8, "caseInsensitiveCompare:", CFSTR("nosni")) )
    {
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v8, kCFStreamSSLPeerName);
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v16, kCFStreamSSLPeerName);
      objc_release(v16);
      v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v17, CFSTR("GCDAsyncSocketSSLPeerNameOff"));
      objc_release(v17);
    }
    v18 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
    v19 = -[NSString isEqualToString:](v18, "isEqualToString:", CFSTR("shadow-tls"));
    objc_release(v18);
    if ( v19 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v21 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("host")));
      objc_release(v20);
      if ( !v21 || !-[__CFString length](v21, "length") )
      {
        objc_release(v21);
        v21 = CFSTR("www.apple.com");
      }
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v21, CFSTR("GCDAsyncSocketShadowTLSPeerName"));
      objc_release(v21);
      goto LABEL_17;
    }
LABEL_22:
    v22 = 0;
    goto LABEL_23;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  v15 = -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("shadow-tls"));
  objc_release(v14);
  if ( !v15 )
  {
    if ( objc_msgSend(v8, "caseInsensitiveCompare:", CFSTR("off"))
      && objc_msgSend(v8, "caseInsensitiveCompare:", CFSTR("nosni")) )
    {
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v8, kCFStreamSSLPeerName);
    }
    else
    {
      v23 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v23, kCFStreamSSLPeerName);
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v24, CFSTR("GCDAsyncSocketSSLPeerNameOff"));
      objc_release(v24);
    }
    goto LABEL_22;
  }
  -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v8, CFSTR("GCDAsyncSocketShadowTLSPeerName"));
LABEL_17:
  v22 = 1;
LABEL_23:
  v25 = objc_retainAutoreleasedReturnValue(-[DLWServer rawPublicKey](self, "rawPublicKey"));
  v26 = v25;
  if ( v25 && objc_msgSend(v25, "length") == (void *)32 )
  {
    v27 = objc_retainAutoreleasedReturnValue(-[DLWServer rawShortId](self, "rawShortId"));
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v26, CFSTR("GCDAsyncSocketRealityPublicKey"));
    if ( v27 )
    {
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v27, CFSTR("GCDAsyncSocketRealityShortID"));
    }
    else
    {
      v28 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v28, CFSTR("GCDAsyncSocketRealityShortID"));
      objc_release(v28);
    }
    objc_release(v27);
  }
  v29 = objc_retainAutoreleasedReturnValue(-[DLWServer pinSHA256](self, "pinSHA256"));
  v30 = v29;
  if ( v29 && objc_msgSend(v29, "length") == (void *)32 )
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v30, CFSTR("GCDAsyncSocketSSLPinSHA256"));
  v31 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v6));
  -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v31, CFSTR("GCDAsyncSocketSSLAllowInsecure"));
  objc_release(v31);
  if ( v22 )
  {
    v32 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v33 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v32, "objectForKeyedSubscript:", CFSTR("version")));
    objc_release(v32);
    if ( ((unsigned int)objc_msgSend(v33, "isEqual:", CFSTR("2")) & 1) != 0
      || (unsigned int)objc_msgSend(v33, "isEqual:", CFSTR("3")) )
    {
      v34 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v35 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v34, "objectForKeyedSubscript:", CFSTR("password")));
      objc_release(v34);
      if ( v35 )
        v36 = v35;
      else
        v36 = &stru_100735290;
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v36, CFSTR("GCDAsyncSocketShadowTLSPassword"));
      v37 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v33, "intValue")));
      -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v37, CFSTR("GCDAsyncSocketShadowTLSVersion"));
      objc_release(v37);
      objc_release(v35);
    }
    objc_release(v33);
  }
  v38 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v38, CFSTR("GCDAsyncSocketUseSessionReused"));
  objc_release(v38);
  if ( objc_msgSend(v9, "count") )
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v9, kCFStreamSSLCertificates);
  v39 = objc_retainAutoreleasedReturnValue(-[DLWServer alpns](self, "alpns"));
  if ( !-[DLWServer supportsHTTP2](self, "supportsHTTP2") )
  {
    v41 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v42 = -[NSString isEqualToString:](v41, "isEqualToString:", CFSTR("xhttp"));
    objc_release(v41);
    v43 = objc_msgSend(v39, "count");
    if ( !v42 )
    {
      if ( !v43 )
        goto LABEL_54;
      goto LABEL_50;
    }
    if ( v43 == (void *)1 )
    {
      v44 = objc_retainAutoreleasedReturnValue(-[DLWServer alpn](self, "alpn"));
      if ( -[NSString isEqualToString:](v44, "isEqualToString:", CFSTR("h2")) )
      {
        objc_release(v44);
      }
      else
      {
        v45 = objc_msgSend(v26, "length");
        objc_release(v44);
        if ( v45 != (void *)32 )
          goto LABEL_50;
      }
    }
    v64[0] = CFSTR("h2");
    v64[1] = CFSTR("http/1.1");
    v40 = v64;
    goto LABEL_53;
  }
  if ( (unsigned int)objc_msgSend(v39, "containsObject:", CFSTR("h2")) )
  {
LABEL_50:
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v39, CFSTR("GCDAsyncSocketSSLALPNProtocols"));
    goto LABEL_54;
  }
  v65[0] = CFSTR("h2");
  v65[1] = CFSTR("http/1.1");
  v40 = v65;
LABEL_53:
  v46 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v40, 2));
  -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v46, CFSTR("GCDAsyncSocketSSLALPNProtocols"));
  objc_release(v46);
LABEL_54:
  if ( -[DLWServer supportsECH](self, "supportsECH") )
  {
    v47 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v48 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v47, "resultForDomain:", v8));
    objc_release(v47);
    if ( !v48 )
      goto LABEL_67;
    v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v48, "ech"));
    objc_release(v49);
    if ( !v49 )
      goto LABEL_67;
    v50 = objc_retainAutoreleasedReturnValue(objc_msgSend(v48, "ech"));
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v50, CFSTR("GCDAsyncSocketSSLECHConfig"));
    objc_release(v50);
    objc_msgSend(v48, "expire");
    v51 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
    -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v51, CFSTR("GCDAsyncSocketSSLECHConfigTTL"));
    objc_release(v51);
    v52 = CFSTR("GCDAsyncSocketSSLECHLookupKey");
    v53 = v12;
    v54 = v8;
    goto LABEL_66;
  }
  if ( -[DLWServer supportsRemoteECH](self, "supportsRemoteECH") )
  {
    v55 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](self, "serverECH"));
    v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v55, "cacheKey"));
    objc_release(v55);
    v56 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v57 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v56, "resultForDomain:", v48));
    objc_release(v56);
    if ( v57 )
    {
      v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v57, "ech"));
      objc_release(v58);
      if ( v58 )
      {
        v59 = objc_retainAutoreleasedReturnValue(objc_msgSend(v57, "ech"));
        -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v59, CFSTR("GCDAsyncSocketSSLECHConfig"));
        objc_release(v59);
        objc_msgSend(v57, "expire");
        v60 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
        -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v60, CFSTR("GCDAsyncSocketSSLECHConfigTTL"));
        objc_release(v60);
        -[NSMutableDictionary setObject:forKey:](v12, "setObject:forKey:", v48, CFSTR("GCDAsyncSocketSSLECHLookupKey"));
      }
    }
    objc_release(v57);
    goto LABEL_67;
  }
  v61 = objc_retainAutoreleasedReturnValue(-[DLWServer ech](self, "ech"));
  v62 = -[NSString length](v61, "length");
  objc_release(v61);
  if ( v62 )
  {
    v48 = objc_retainAutoreleasedReturnValue(-[DLWServer rawECH](self, "rawECH"));
    if ( !objc_msgSend(v48, "length") )
    {
LABEL_67:
      objc_release(v48);
      goto LABEL_68;
    }
    v52 = CFSTR("GCDAsyncSocketSSLECHConfig");
    v53 = v12;
    v54 = v48;
LABEL_66:
    -[NSMutableDictionary setObject:forKey:](v53, "setObject:forKey:", v54, v52);
    goto LABEL_67;
  }
LABEL_68:
  objc_release(v39);
  objc_release(v30);
  objc_release(v26);
  objc_release(v13);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v12);
}
