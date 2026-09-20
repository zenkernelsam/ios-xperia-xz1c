// -[DLWXHTTP2Socket tlsSettingsForTcpSocket:] @ 0x1000bea50
id __cdecl -[DLWXHTTP2Socket tlsSettingsForTcpSocket:](DLWXHTTP2Socket *self, SEL a2, id a3)
{
  id v4; // x21
  DLWServer *v5; // x21
  id v6; // x19
  DLWXHTTPConfig *v7; // x21
  NSString *v8; // x23
  void *v9; // x24
  DLWXHTTPConfig *v10; // x25
  NSString *v11; // x26
  unsigned __int8 v12; // w27
  DLWXHTTPConfig *v13; // x23
  NSString *v14; // x24
  DLWXHTTPConfig *v15; // x22
  NSString *v16; // x23
  DLWXHTTPConfig *v17; // x24
  NSString *v18; // x25
  NSComparisonResult v19; // x26
  DLWXHTTPConfig *v20; // x20
  NSString *v21; // x22
  DLWServer *v23; // x20
  const __CFString *v24; // x0
  __CFString *v25; // x22
  const __CFString *v26; // x2
  NSNumber *v27; // x20

  if ( !-[DLWXHTTPSocket closed](self, "closed", a3) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer backendTlsSettings](v5, "backendTlsSettings"));
    objc_release(v5);
    if ( -[DLWXHTTP2Socket downloadSide](self, "downloadSide") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v7, "downloadServerName"));
      if ( -[NSString length](v8, "length") )
      {
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("GCDAsyncSocketSSLSNI")));
        v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v10, "downloadServerName"));
        v12 = (unsigned __int8)objc_msgSend(v9, "isEqualToString:", v11);
        objc_release(v11);
        objc_release(v10);
        objc_release(v9);
        objc_release(v8);
        objc_release(v7);
        if ( (v12 & 1) == 0 )
        {
          v4 = objc_msgSend(v6, "mutableCopy");
          v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v13, "downloadServerName"));
          objc_msgSend(v4, "setObject:forKeyedSubscript:", v14, CFSTR("GCDAsyncSocketSSLSNI"));
          objc_release(v14);
          objc_release(v13);
          v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
          v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v15, "downloadServerName"));
          if ( -[NSString caseInsensitiveCompare:](v16, "caseInsensitiveCompare:", CFSTR("off")) )
          {
            v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v17, "downloadServerName"));
            v19 = -[NSString caseInsensitiveCompare:](v18, "caseInsensitiveCompare:", CFSTR("nosni"));
            objc_release(v18);
            objc_release(v17);
            objc_release(v16);
            objc_release(v15);
            if ( v19 )
            {
              v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
              v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig downloadServerName](v20, "downloadServerName"));
              objc_msgSend(v4, "setObject:forKeyedSubscript:", v21, kCFStreamSSLPeerName);
              objc_release(v21);
              objc_release(v20);
              objc_msgSend(v4, "removeObjectForKey:", CFSTR("GCDAsyncSocketSSLPeerNameOff"));
LABEL_11:
              objc_release(v6);
              return objc_autoreleaseReturnValue(v4);
            }
          }
          else
          {
            objc_release(v16);
            objc_release(v15);
          }
          v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
          v24 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v23, "host"));
          v25 = (__CFString *)v24;
          if ( v24 )
            v26 = v24;
          else
            v26 = &stru_100735290;
          objc_msgSend(v4, "setObject:forKeyedSubscript:", v26, kCFStreamSSLPeerName);
          objc_release(v25);
          objc_release(v23);
          v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          objc_msgSend(v4, "setObject:forKeyedSubscript:", v27, CFSTR("GCDAsyncSocketSSLPeerNameOff"));
          objc_release(v27);
          goto LABEL_11;
        }
      }
      else
      {
        objc_release(v8);
        objc_release(v7);
      }
    }
    v4 = objc_retain(v6);
    goto LABEL_11;
  }
  v4 = 0;
  return objc_autoreleaseReturnValue(v4);
}
