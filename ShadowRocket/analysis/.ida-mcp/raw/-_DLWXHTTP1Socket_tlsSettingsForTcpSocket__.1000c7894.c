// -[DLWXHTTP1Socket tlsSettingsForTcpSocket:] @ 0x1000c7894
id __cdecl -[DLWXHTTP1Socket tlsSettingsForTcpSocket:](DLWXHTTP1Socket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x20
  unsigned int v6; // w22
  DLWServer *v7; // x22
  id v8; // x20
  DLWChainSocket *v9; // x22
  DLWXHTTPConfig *v10; // x24
  NSString *v11; // x25
  void *v12; // x26
  DLWXHTTPConfig *v13; // x27
  NSString *v14; // x28
  unsigned __int8 v15; // w23
  id v16; // x22
  DLWXHTTPConfig *v17; // x23
  NSString *v18; // x24
  DLWXHTTPConfig *v19; // x23
  NSString *v20; // x24
  DLWXHTTPConfig *v21; // x25
  NSString *v22; // x26
  NSComparisonResult v23; // x27
  DLWXHTTPConfig *v24; // x21
  NSString *v25; // x23
  DLWServer *v27; // x21
  const __CFString *v28; // x0
  __CFString *v29; // x23
  const __CFString *v30; // x2
  NSNumber *v31; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
  v6 = -[DLWServer tls](v5, "tls");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v7, "backendTlsSettings"));
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP1Socket download](self, "download"));
    if ( -[DLWChainSocket isEqualSocket:](v9, "isEqualSocket:", v4) )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v10, "downloadServerName"));
      if ( -[NSString length](v11, "length") )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v13, "downloadServerName"));
        v15 = (unsigned __int8)objc_msgSend(v12, "isEqualToString:", v14);
        objc_release(v14);
        objc_release(v13);
        objc_release(v12);
        objc_release(v11);
        objc_release(v10);
        objc_release(v9);
        if ( (v15 & 1) == 0 )
        {
          v16 = objc_msgSend(v8, "mutableCopy");
          v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v17, "downloadServerName"));
          objc_msgSend(v16, "setObject:forKeyedSubscript:", v18, CFSTR("GCDAsyncSocketSSLSNI"));
          objc_release(v18);
          objc_release(v17);
          v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v19, "downloadServerName"));
          if ( -[NSString caseInsensitiveCompare:](v20, "caseInsensitiveCompare:", CFSTR("off")) )
          {
            v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
            v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v21, "downloadServerName"));
            v23 = -[NSString caseInsensitiveCompare:](v22, "caseInsensitiveCompare:", CFSTR("nosni"));
            objc_release(v22);
            objc_release(v21);
            objc_release(v20);
            objc_release(v19);
            if ( v23 )
            {
              v24 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
              v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v24, "downloadServerName"));
              objc_msgSend(v16, "setObject:forKeyedSubscript:", v25, kCFStreamSSLPeerName);
              objc_release(v25);
              objc_release(v24);
              objc_msgSend(v16, "removeObjectForKey:", CFSTR("GCDAsyncSocketSSLPeerNameOff"));
LABEL_12:
              objc_release(v8);
              goto LABEL_13;
            }
          }
          else
          {
            objc_release(v20);
            objc_release(v19);
          }
          v27 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
          v28 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v27, "host"));
          v29 = (__CFString *)v28;
          if ( v28 )
            v30 = v28;
          else
            v30 = &stru_100735290;
          objc_msgSend(v16, "setObject:forKeyedSubscript:", v30, kCFStreamSSLPeerName);
          objc_release(v29);
          objc_release(v27);
          v31 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          objc_msgSend(v16, "setObject:forKeyedSubscript:", v31, CFSTR("GCDAsyncSocketSSLPeerNameOff"));
          objc_release(v31);
          goto LABEL_12;
        }
LABEL_11:
        v16 = objc_retain(v8);
        goto LABEL_12;
      }
      objc_release(v11);
      objc_release(v10);
    }
    objc_release(v9);
    goto LABEL_11;
  }
  v16 = 0;
LABEL_13:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v16);
}
