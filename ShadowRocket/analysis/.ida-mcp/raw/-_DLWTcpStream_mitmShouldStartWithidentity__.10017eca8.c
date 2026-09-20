// -[DLWTcpStream mitmShouldStartWithidentity:] @ 0x10017eca8
bool __cdecl -[DLWTcpStream mitmShouldStartWithidentity:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  void *v6; // x20
  void *v7; // x21
  id v8; // x20
  OpenSSLContext *v9; // x21
  DLWLogger *v10; // x23
  NSNumber *v11; // x22
  const __CFString *v12; // x3
  DLWLogger *v13; // x20
  NSNumber *v14; // x21
  bool v15; // w21
  void *v16; // x23
  int v17; // w24
  void *v18; // x0
  __int64 v20; // x2
  __int64 v21; // x3
  __int64 v22; // x4
  __int64 v23; // x5
  __int64 v24; // x6
  __int64 v25; // x7
  DLWLogger *v26; // x24
  NSNumber *v27; // x22
  __int128 v28; // [xsp+0h] [xbp-50h] BYREF
  __int128 v29; // [xsp+10h] [xbp-40h]
  __int128 v30; // [xsp+20h] [xbp-30h]
  __int128 v31; // [xsp+30h] [xbp-20h]
  __int64 v32; // [xsp+40h] [xbp-10h]
  __int64 v33; // [xsp+48h] [xbp-8h]

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "certs"));
    v7 = objc_msgSend(v6, "count");
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
      v9 = (OpenSSLContext *)OpenSSLCreateContextWithProfile(1, 1, 0);
      if ( (unsigned int)OpenSSLSetIOFuncs((__int64)v9, (__int64)sub_10017F104, (__int64)sub_10017F11C) )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          *(_QWORD *)&v28 = v11;
          v12 = CFSTR("tcp stream <%@> Error in SSLSetIOFuncs");
LABEL_21:
          -[DLWLogger log:format:](v10, "log:format:", 0, v12, (_QWORD)v28);
          v18 = v11;
          goto LABEL_22;
        }
      }
      else if ( (unsigned int)OpenSSLSetConnection((__int64)v9, (__int64)self) )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          *(_QWORD *)&v28 = v11;
          v12 = CFSTR("tcp stream <%@> Error in SSLSetConnection");
          goto LABEL_21;
        }
      }
      else if ( (unsigned int)SSL_set_tlsext_idna_sni((__int64)v9->var0, v8) )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          *(_QWORD *)&v28 = v11;
          v12 = CFSTR("tcp stream <%@> Error in SSLSetPeerDomainName");
          goto LABEL_21;
        }
      }
      else if ( (unsigned int)OpenSSLSetProtocolVersionMin(v9, 769) )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          *(_QWORD *)&v28 = v11;
          v12 = CFSTR("tcp stream <%@> Error in SSLSetProtocolVersionMin");
          goto LABEL_21;
        }
      }
      else
      {
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "certs"));
        v17 = OpenSSLSetCertificates(v9);
        objc_release(v16);
        if ( !v17 )
        {
          if ( (unsigned int)objc_msgSend(v5, "http2") )
          {
            *((_QWORD *)&v28 + 1) = CFSTR("h2");
            *(_QWORD *)&v29 = CFSTR("http/1.1");
            v10 = objc_retainAutoreleasedReturnValue(
                    +[NSArray arrayWithObjects:count:](
                      &OBJC_CLASS___NSArray,
                      "arrayWithObjects:count:",
                      (char *)&v28 + 8,
                      2));
            if ( (unsigned int)OpenSSLSetALPNProtocols(
                                 v9,
                                 v10,
                                 v20,
                                 v21,
                                 v22,
                                 v23,
                                 v24,
                                 v25,
                                 v28,
                                 v29,
                                 v30,
                                 v31,
                                 v32,
                                 v33) )
            {
              if ( byte_100804E10 != 1 )
                goto LABEL_23;
              v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
              -[DLWLogger log:format:](
                v26,
                "log:format:",
                0,
                CFSTR("tcp stream <%@> Error in OpenSSLSetALPNProtocols"),
                v27);
              objc_release(v27);
              v18 = v26;
LABEL_22:
              objc_release(v18);
LABEL_23:
              objc_release(v10);
              goto LABEL_24;
            }
            objc_release(v10);
          }
          v9->var9 = (unsigned __int8)objc_msgSend(v5, "http2");
          self->mitmSSLRef = v9;
          v15 = 1;
          goto LABEL_25;
        }
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          *(_QWORD *)&v28 = v11;
          v12 = CFSTR("tcp stream <%@> Error in SSLSetCertificate");
          goto LABEL_21;
        }
      }
LABEL_24:
      OpenSSLSetConnection((__int64)v9, 0);
      OpenSSLFree(v9);
      v15 = 0;
LABEL_25:
      objc_release(v8);
      goto LABEL_26;
    }
  }
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v13, "log:format:", 0, CFSTR("tcp stream <%@> Error in SSLSetCertificate"), v14);
    objc_release(v14);
    objc_release(v13);
  }
  v15 = 0;
LABEL_26:
  objc_release(v5);
  return v15;
}
