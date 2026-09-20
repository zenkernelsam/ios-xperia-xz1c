// -[DLWBackend sslContextWithSettings:] @ 0x1000d8114 size=0x5b0
OpenSSLContext *__cdecl -[DLWBackend sslContextWithSettings:](DLWBackend *self, SEL a2, id a3)
{
  id v3; // x19
  GCDSSLSessionCache *v4; // x21
  OpenSSLContext *v5; // x20
  __int64 v6; // x0
  __int64 v7; // x21
  __int64 v8; // x0
  __int64 v9; // x0
  void *v10; // x0
  void *v11; // x22
  void *v12; // x21
  void *v13; // x22
  void *v14; // x21
  const char *v15; // x0
  NSData *v16; // x22
  GCDSSLSessionCache *v17; // x24
  ssl_session_st *v18; // x23
  void *v19; // x22
  __int64 v20; // x0
  void *v21; // x21
  void *v22; // x23
  void *v23; // x25
  void *v24; // x24
  void *v25; // x21
  __int64 v26; // x0
  __int64 v27; // x2
  __int64 v28; // x3
  __int64 v29; // x4
  __int64 v30; // x5
  __int64 v31; // x6
  __int64 v32; // x7
  void *v33; // x23
  __int64 v34; // x0
  void *v35; // x22
  __int64 v36; // x0
  void *v37; // x23
  void *v38; // x24
  void *v39; // x23
  __int64 v40; // x0
  void *v41; // x22
  __int64 v42; // x0
  __int128 v44; // [xsp+0h] [xbp-50h]
  __int128 v45; // [xsp+10h] [xbp-40h]
  __int128 v46; // [xsp+20h] [xbp-30h]
  __int128 v47; // [xsp+30h] [xbp-20h]
  __int64 v48; // [xsp+40h] [xbp-10h]
  __int64 v49; // [xsp+48h] [xbp-8h]

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  v5 = -[GCDSSLSessionCache contextRef](v4, "contextRef");
  objc_release(v4);
  v6 = sub_1002A3C54();
  v7 = sub_1002A2DDC(v6);
  v8 = sub_1002A3C54();
  v9 = sub_1002A2DDC(v8);
  sub_10035B988(v5->var0, v7, v9);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", kCFStreamSSLPeerName));
  v11 = v10;
  if ( v10 && objc_msgSend(v10, "caseInsensitiveCompare:", CFSTR("off")) )
    SSL_set_tlsext_idna_sni((__int64)v5->var0, v11);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketSSLAllowInsecure")));
  objc_release(v11);
  if ( v12 )
    objc_msgSend(v12, "boolValue");
  OpenSSLSetVerifyMode(v5);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketUseOCSPStapling")));
  objc_release(v12);
  if ( v13 && (unsigned int)objc_msgSend(v13, "boolValue") )
    sub_10035F33C(v5->var0, 1);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketUseSessionReused")));
  objc_release(v13);
  if ( v14 )
  {
    if ( (unsigned int)objc_msgSend(v14, "boolValue") )
    {
      v5->var11 = 1;
      v15 = (const char *)sub_10035E0F0(v5->var0, 0);
      if ( v15 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v15, strlen(v15)));
        v17 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
        v18 = -[GCDSSLSessionCache sessionForKey:](v17, "sessionForKey:", v16);
        objc_release(v17);
        if ( v18 )
          sub_1003658B0(v5->var0, v18);
        objc_release(v16);
      }
    }
  }
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", kCFStreamSSLCertificates));
  objc_release(v14);
  v20 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v19, v20) & 1) != 0 && objc_msgSend(v19, "count") == (void *)3 )
  {
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "firstObject"));
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "objectAtIndex:", 1));
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "lastObject"));
    v24 = objc_msgSend(v23, "intValue");
    objc_release(v23);
    if ( (unsigned int)sub_10035036C(
                         v5->var0,
                         objc_msgSend(objc_retainAutorelease(v21), "bytes"),
                         (int)objc_msgSend(v21, "length")) == 1 )
      sub_100361D2C(v24, v5->var0, objc_msgSend(objc_retainAutorelease(v22), "bytes"), objc_msgSend(v22, "length"));
    objc_release(v22);
    objc_release(v21);
  }
  v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketSSLALPNProtocols")));
  v26 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v25, v26) & 1) != 0 && objc_msgSend(v25, "count") )
    OpenSSLSetALPNProtocols(v5, v25, v27, v28, v29, v30, v31, v32, v44, v45, v46, v47, v48, v49);
  v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketSSLProtocolVersionMin")));
  objc_release(v19);
  v34 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v33, v34) & 1) != 0 )
    OpenSSLSetProtocolVersionMin(v5, (unsigned __int16)objc_msgSend(v33, "intValue"));
  v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketRealityPublicKey")));
  objc_release(v33);
  v36 = objc_opt_class(&OBJC_CLASS___NSData);
  if ( (objc_opt_isKindOfClass(v35, v36) & 1) != 0 && objc_msgSend(v35, "length") == (void *)32 )
  {
    v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketRealityShortID")));
    v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketRealityVersionID")));
    OpenSSLEnableReality(
      v5,
      objc_msgSend(objc_retainAutorelease(v35), "bytes"),
      objc_msgSend(objc_retainAutorelease(v38), "UTF8String"),
      objc_msgSend(v37, "unsignedLongLongValue"));
    objc_release(v38);
    objc_release(v37);
  }
  v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfig")));
  objc_release(v35);
  v40 = objc_opt_class(&OBJC_CLASS___NSData);
  if ( (objc_opt_isKindOfClass(v39, v40) & 1) != 0 && objc_msgSend(v39, "length") )
    OpenSSLEnableECH(
      v5,
      (__int64)objc_msgSend(objc_retainAutorelease(v39), "bytes"),
      (__int64)objc_msgSend(v39, "length"));
  v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("GCDAsyncSocketSSLPinSHA256")));
  objc_release(v39);
  v42 = objc_opt_class(&OBJC_CLASS___NSData);
  if ( (objc_opt_isKindOfClass(v41, v42) & 1) != 0 )
    OpenSSLSetPinSHA256(
      (__int64)v5,
      objc_msgSend(objc_retainAutorelease(v41), "bytes"),
      (__int64)objc_msgSend(v41, "length"));
  objc_release(v25);
  objc_release(v41);
  objc_release(v3);
  return v5;
}