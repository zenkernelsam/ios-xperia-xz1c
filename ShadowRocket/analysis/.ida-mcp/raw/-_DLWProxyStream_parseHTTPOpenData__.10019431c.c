// -[DLWProxyStream parseHTTPOpenData:] @ 0x10019431c
void __cdecl -[DLWProxyStream parseHTTPOpenData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPParser *v5; // x21
  void *v6; // x22
  NSString *v7; // x21
  NSUInteger v8; // x22
  DLWHTTPParser *v9; // x21
  unsigned int v10; // w22
  DLWRuleManager *v11; // x21
  NSString *v12; // x22
  unsigned int v13; // w23
  DLWLogger *v14; // x21
  NSNumber *v15; // x22
  NSString *v16; // x23
  NSData *v17; // x21
  GCDAsyncSocket *v18; // x20
  void *v19; // x0
  GCDAsyncSocket *v20; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v6 = -[DLWHTTPParser parseData:](v5, "parseData:", v4);
  objc_release(v5);
  if ( v6 != objc_msgSend(v4, "length") )
    goto LABEL_12;
  if ( (-[DLWBaseStream flags](self, "flags") & 4) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v8 = -[NSString length](v7, "length");
    objc_release(v7);
    if ( v8 )
    {
      if ( !-[DLWProxyStream validateHTTPProxyShareAuthentication](self, "validateHTTPProxyShareAuthentication") )
        goto LABEL_14;
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      v10 = -[DLWHTTPParser method](v9, "method");
      objc_release(v9);
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x400);
      if ( v10 == 5 )
      {
        if ( (-[DLWProxyStream features](self, "features") & 4) != 0 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
          v13 = -[DLWRuleManager mitmDecryptWithHost:port:](
                  v11,
                  "mitmDecryptWithHost:port:",
                  v12,
                  -[DLWScriptStream port](self, "port"));
          objc_release(v12);
          objc_release(v11);
          if ( v13 )
          {
            -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800);
            if ( byte_100804E10 == 1 )
            {
              v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
              v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
              -[DLWLogger log:format:](
                v14,
                "log:format:",
                3,
                CFSTR("proxy stream <%@> mitm ssl host => %@:%hu"),
                v15,
                v16,
                -[DLWScriptStream port](self, "port"));
              objc_release(v16);
              objc_release(v15);
              objc_release(v14);
            }
            v17 = objc_retainAutoreleasedReturnValue(
                    +[NSData dataWithBytes:length:](
                      &OBJC_CLASS___NSData,
                      "dataWithBytes:length:",
                      "HTTP/1.1 200 Connection established\r\n\r\n",
                      39));
            v18 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
            -[GCDAsyncSocket writeData:withTimeout:tag:](v18, "writeData:withTimeout:tag:", v17, -8, -1.0);
            objc_release(v18);
            v19 = v17;
            goto LABEL_13;
          }
        }
      }
      else
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x1000);
        if ( -[DLWBaseStream type](self, "type") )
        {
          -[DLWProxyStream parseLocalRequestWithData:](self, "parseLocalRequestWithData:", v4);
          goto LABEL_14;
        }
      }
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80000);
      -[DLWProxyStream lookupWithPendingData:](self, "lookupWithPendingData:", v4);
      goto LABEL_14;
    }
LABEL_12:
    v20 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket disconnect](v20, "disconnect");
    v19 = v20;
LABEL_13:
    objc_release(v19);
    goto LABEL_14;
  }
  -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
  -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -10, 2048);
LABEL_14:
  objc_release(v4);
}
