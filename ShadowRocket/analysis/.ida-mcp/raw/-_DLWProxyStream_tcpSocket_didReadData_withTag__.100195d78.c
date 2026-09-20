// -[DLWProxyStream tcpSocket:didReadData:withTag:] @ 0x100195d78
void __cdecl -[DLWProxyStream tcpSocket:didReadData:withTag:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v7; // x20
  DLWNetworkUsage *v8; // x21
  id v9; // x21
  DLWHTTPParser *v10; // x20
  unsigned int v11; // w22
  DLWLogger *v12; // x21
  NSNumber *v13; // x19
  DLWChainSocket *v14; // x21
  unsigned __int8 v15; // w22
  DLWNetworkUsage *v16; // x21
  DLWBackend *v17; // x21
  char v18; // w22
  DLWBackend *v19; // x21
  void *v20; // x22
  DLWBackend *v21; // x20
  unsigned int v22; // w21
  DLWChainSocket *v23; // x20
  unsigned __int8 v24; // w21
  DLWBackend *v25; // x20
  __int64 v26; // [xsp+8h] [xbp-28h] BYREF

  v7 = objc_retain(a4);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( (-[DLWBaseStream flags](self, "flags") & 0x4000) == 0 )
  {
    if ( a5 != -6 )
      goto LABEL_26;
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x40);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFBFFFFFF);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      v15 = -[DLWChainSocket supportsMux](v14, "supportsMux");
      objc_release(v14);
      if ( (v15 & 1) == 0 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxyInBytes:](v16, "proxyInBytes:", objc_msgSend(v7, "length"));
        objc_release(v16);
      }
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v18 = objc_opt_respondsToSelector(v17, "backendReadData:state:");
      objc_release(v17);
      if ( (v18 & 1) != 0 )
      {
        v26 = 0;
        v19 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendReadData:state:](v19, "backendReadData:state:", v7, &v26));
        objc_release(v7);
        objc_release(v19);
        if ( v26 == 4 )
        {
          v21 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          v22 = (unsigned int)-[DLWBackend backendHandshake](v21, "backendHandshake");
          objc_release(v21);
          if ( v22 )
            -[DLWProxyStream socketDidHandshake](self, "socketDidHandshake");
        }
        else if ( (v26 & 2) != 0 )
        {
          if ( (v26 & 0x10) == 0 )
          {
            v23 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
            v24 = -[DLWChainSocket supportsMux](v23, "supportsMux");
            objc_release(v23);
            if ( (v24 & 1) == 0 )
            {
              v25 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
              -[DLWBackend fallback](v25, "fallback");
              objc_release(v25);
            }
          }
          if ( !objc_msgSend(v20, "length") )
          {
            -[DLWProxyStream close](self, "close");
            v7 = v20;
            goto LABEL_26;
          }
          -[DLWProxyStream backendClose](self, "backendClose");
          -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
        }
      }
      else
      {
        v20 = v7;
      }
      if ( !objc_msgSend(v20, "length") )
      {
        v9 = v20;
LABEL_22:
        if ( (-[DLWBaseStream flags](self, "flags") & 1) == 0 )
        {
          -[DLWProxyStream readRemoteData](self, "readRemoteData");
          if ( (-[DLWBaseStream flags](self, "flags") & 0x200) != 0 )
            -[DLWProxyStream readLocalData](self, "readLocalData");
        }
        v7 = v9;
        goto LABEL_26;
      }
      v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream parseResponseWithData:](self, "parseResponseWithData:", v20));
      objc_release(v20);
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage directInBytes:](v8, "directInBytes:", objc_msgSend(v7, "length"));
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream parseResponseWithData:](self, "parseResponseWithData:", v7));
      objc_release(v7);
      if ( -[DLWBaseStream type](self, "type") == 2 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
        v11 = -[DLWHTTPParser statusCode](v10, "statusCode") - 300;
        objc_release(v10);
        if ( v11 <= 0x63 )
        {
          -[DLWProxyStream parseDirectResponse:](self, "parseDirectResponse:", v9);
          goto LABEL_22;
        }
LABEL_20:
        -[DLWProxyStream writeLocalWithData:](self, "writeLocalWithData:", v9);
        goto LABEL_22;
      }
    }
    if ( -[DLWScriptStream isResponseScriptEnabled](self, "isResponseScriptEnabled") )
    {
      -[DLWScriptStream scriptStreamWriteLocalWithData:](self, "scriptStreamWriteLocalWithData:", v9);
      goto LABEL_22;
    }
    goto LABEL_20;
  }
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("proxy stream <%@> reject drop proxy request"), v13);
    objc_release(v13);
    objc_release(v12);
  }
LABEL_26:
  objc_release(v7);
}
