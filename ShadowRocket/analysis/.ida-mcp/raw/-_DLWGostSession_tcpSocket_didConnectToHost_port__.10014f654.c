// -[DLWGostSession tcpSocket:didConnectToHost:port:] @ 0x10014f654 size=0x6c4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWGostSession tcpSocket:didConnectToHost:port:](
        DLWGostSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x24
  id v8; // x19
  NSString *v9; // x21
  DLWLogger *v10; // x22
  NSString *v11; // x23
  NSString *v12; // x24
  DLWServer *v13; // x26
  NSString *v14; // x27
  DLWServer *v15; // x28
  __CFString *v16; // x25
  DLWMuxSessionDelegate *v17; // x22
  wa_shadowsocks_crypto_s *decryptor; // x0
  unsigned __int64 v19; // x2
  double v20; // d0
  void *v21; // x0
  __int64 v22; // x3
  NSArray *v23; // x26
  void *v24; // x0
  void *v25; // x25
  __int64 v26; // x23
  void *i; // x24
  __int64 v28; // x27
  DLWServer *v29; // x28
  NSDictionary *v30; // x22
  NSString *v31; // x27
  DLWLogger *v32; // x22
  NSString *v33; // x20
  void *v34; // x0
  DLWServer *v35; // x26
  id v36; // x27
  DLWServer *v37; // x0
  NSString *v38; // x0
  DLWServer *v39; // x22
  NSDictionary *v40; // x25
  NSString *v41; // x27
  NSUInteger v42; // x28
  DLWServer *v43; // x0
  DLWRuleManager *v44; // x21
  unsigned __int8 v45; // w22
  __int64 v46; // x8
  __CFString *v47; // x22
  NSString *v48; // x22
  NSString *v49; // x23
  NSData *v50; // x24
  DLWChainSocket *v51; // x20
  NSString *v52; // [xsp+18h] [xbp-168h]
  __int64 v53; // [xsp+20h] [xbp-160h]
  NSData *v54; // [xsp+28h] [xbp-158h]
  __int128 v55; // [xsp+30h] [xbp-150h] BYREF
  __int128 v56; // [xsp+40h] [xbp-140h]
  __int128 v57; // [xsp+50h] [xbp-130h]
  __int128 v58; // [xsp+60h] [xbp-120h]
  _BYTE v59[128]; // [xsp+78h] [xbp-108h] BYREF
  _QWORD v60[3]; // [xsp+F8h] [xbp-88h] BYREF
  _BYTE __buf[16]; // [xsp+110h] [xbp-70h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = (NSString *)objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("gost session <%@> connect to host => %@:%hu"), v11, v9, v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  if ( -[DLWGostSession usingWS](self, "usingWS") )
  {
    v53 = v5;
    arc4random_buf(__buf, 0x10u);
    v54 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              __buf,
              16,
              0));
    v12 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v54, "base64EncodedStringWithOptions:", 0));
    if ( -[DLWGostSession usingTrojan](self, "usingTrojan") )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v13, "path"));
      if ( -[NSString length](v14, "length") )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v15, "path"));
        objc_release(v15);
      }
      else
      {
        v16 = CFSTR("/");
      }
      objc_release(v14);
      objc_release(v13);
      v35 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](v35, "obfsHost"));
      objc_release(v36);
      objc_release(v35);
      v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v23 = (NSArray *)v37;
      if ( v36 )
      {
        v38 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer obfsHost](v37, "obfsHost"));
      }
      else
      {
        v41 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v37, "peer"));
        v42 = -[NSString length](v41, "length");
        objc_release(v41);
        objc_release(v23);
        v43 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
        v23 = (NSArray *)v43;
        if ( v42 )
          v38 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v43, "peer"));
        else
          v38 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v43, "host"));
      }
      v31 = v38;
    }
    else
    {
      v60[0] = CFSTR("peer");
      v60[1] = CFSTR("host");
      v60[2] = CFSTR("address");
      v55 = 0u;
      v56 = 0u;
      v57 = 0u;
      v58 = 0u;
      v23 = objc_retain(objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v60, 3)));
      v24 = -[NSArray countByEnumeratingWithState:objects:count:](
              v23,
              "countByEnumeratingWithState:objects:count:",
              &v55,
              v59,
              16);
      if ( v24 )
      {
        v25 = v24;
        v52 = v12;
        v26 = *(_QWORD *)v56;
        while ( 2 )
        {
          for ( i = 0; i != v25; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v56 != v26 )
              objc_enumerationMutation(v23);
            v28 = *(_QWORD *)(*((_QWORD *)&v55 + 1) + 8LL * (_QWORD)i);
            v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
            v30 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v29, "pluginParam"));
            v31 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", v28));
            objc_release(v30);
            objc_release(v29);
            if ( -[NSString length](v31, "length") )
            {
              objc_release(v9);
              goto LABEL_24;
            }
            objc_release(v31);
          }
          v25 = -[NSArray countByEnumeratingWithState:objects:count:](
                  v23,
                  "countByEnumeratingWithState:objects:count:",
                  &v55,
                  v59,
                  16);
          if ( v25 )
            continue;
          break;
        }
        v31 = v9;
LABEL_24:
        v12 = v52;
      }
      else
      {
        v31 = v9;
      }
      objc_release(v23);
      v39 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v40 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v39, "pluginParam"));
      v9 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v40, "objectForKeyedSubscript:", CFSTR("path")));
      objc_release(v40);
      objc_release(v39);
      if ( -[NSString length](v9, "length") )
      {
        v16 = (__CFString *)v9;
        goto LABEL_40;
      }
      v16 = CFSTR("/ws");
    }
    objc_release(v9);
LABEL_40:
    objc_release(v23);
    v44 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v45 = -[DLWRuleManager skipHTTPHostPort](v44, "skipHTTPHostPort");
    objc_release(v44);
    if ( (v45 & 1) != 0 )
    {
LABEL_41:
      v9 = v31;
LABEL_47:
      if ( ((unsigned int)-[__CFString hasPrefix:](v16, "hasPrefix:", CFSTR("/")) & 1) == 0 )
      {
        v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("/"), "stringByAppendingString:", v16));
        objc_release(v16);
        v16 = v47;
      }
      v48 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("GET %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: Mozilla/5.0\r\nSec-WebSocket-Key: %@\r\nSec-WebSocket-Version: 13\r\nConnection: Upgrade\r\nUpgrade: websocket\r\n\r\n"),
                v16,
                v9,
                v12));
      v49 = v12;
      v50 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v48, "dataUsingEncoding:", 4));
      v51 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
      -[DLWChainSocket writeData:withTimeout:tag:](v51, "writeData:withTimeout:tag:", v50, -1, -1.0);
      objc_release(v51);
      objc_msgSend(v8, "readDataWithTimeout:tag:", 5, -1.0);
      objc_release(v50);
      objc_release(v48);
      objc_release(v16);
      objc_release(v49);
      v34 = v54;
      goto LABEL_50;
    }
    if ( (unsigned int)objc_msgSend(v8, "isSecure") )
    {
      v46 = v53;
      if ( (_DWORD)v53 == 443 )
        goto LABEL_41;
    }
    else
    {
      v46 = v53;
      if ( (_DWORD)v53 == 80 )
        goto LABEL_41;
    }
    v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v31, v46));
    objc_release(v31);
    goto LABEL_47;
  }
  if ( -[DLWGostSession usingTrojan](self, "usingTrojan") )
    -[DLWGostSession sendTrojanUserHash](self, "sendTrojanUserHash");
  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidHandshake:](v17, "muxSessionDidHandshake:", self);
  objc_release(v17);
  decryptor = self->decryptor;
  if ( !decryptor )
  {
    v20 = -1.0;
    v21 = v8;
    v19 = 8;
    v22 = 1;
    goto LABEL_22;
  }
  v19 = sub_10017B9A8(decryptor);
  v20 = -1.0;
  if ( v19 )
  {
    v21 = v8;
    v22 = 4;
LABEL_22:
    objc_msgSend(v21, "readDataToLength:withTimeout:tag:", v19, v22, v20);
    goto LABEL_26;
  }
  objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, 4, -1.0);
LABEL_26:
  if ( byte_100804E10 == 1 )
  {
    v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v33 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v32, "log:format:", 3, CFSTR("gost session <%@> handshake success"), v33);
    objc_release(v33);
    v34 = v32;
LABEL_50:
    objc_release(v34);
  }
  objc_release(v9);
  objc_release(v8);
}