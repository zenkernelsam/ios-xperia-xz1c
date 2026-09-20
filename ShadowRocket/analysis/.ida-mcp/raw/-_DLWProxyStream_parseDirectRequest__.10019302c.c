// -[DLWProxyStream parseDirectRequest:] @ 0x10019302c
void __cdecl -[DLWProxyStream parseDirectRequest:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x22
  NSURLComponents *v6; // x20
  NSArray *v7; // x23
  void *v8; // x0
  void *v9; // x24
  id v10; // x20
  __int64 v11; // x28
  void *i; // x19
  void *v13; // x25
  void *v14; // x26
  unsigned int v15; // w27
  void *v16; // x22
  void *v17; // x24
  void *v18; // x25
  DLWLogger *v19; // x23
  NSNumber *v20; // x24
  GCDAsyncSocket *v21; // x0
  GCDAsyncSocket *v22; // x23
  void *v23; // x24
  void *v24; // x24
  void *v25; // x24
  unsigned int v26; // w25
  void *v27; // x24
  void *v28; // x25
  GCDAsyncSocket *v29; // x24
  NSString *v30; // x25
  void *v31; // x24
  void *v32; // x25
  void *v33; // x25
  void *v34; // x25
  GCDAsyncSocket *v35; // x26
  NSMutableData *v36; // x25
  NSString *v37; // x26
  NSURLComponents *v38; // [xsp+18h] [xbp-128h]
  __int128 v39; // [xsp+20h] [xbp-120h] BYREF
  __int128 v40; // [xsp+30h] [xbp-110h]
  __int128 v41; // [xsp+40h] [xbp-100h]
  __int128 v42; // [xsp+50h] [xbp-F0h]
  _BYTE v43[128]; // [xsp+60h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSURLComponents componentsWithString:](&OBJC_CLASS___NSURLComponents, "componentsWithString:", v5));
  objc_release(v5);
  v41 = 0u;
  v42 = 0u;
  v39 = 0u;
  v40 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(-[NSURLComponents queryItems](v6, "queryItems"));
  v8 = -[NSArray countByEnumeratingWithState:objects:count:](
         v7,
         "countByEnumeratingWithState:objects:count:",
         &v39,
         v43,
         16);
  if ( v8 )
  {
    v9 = v8;
    v38 = v6;
    v10 = v4;
    v11 = *(_QWORD *)v40;
    while ( 2 )
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v40 != v11 )
          objc_enumerationMutation(v7);
        v13 = *(void **)(*((_QWORD *)&v39 + 1) + 8LL * (_QWORD)i);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
        v15 = (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("url"));
        objc_release(v14);
        if ( v15 )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
          v17 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSData), "initWithBase64EncodedString:options:", v16, 0);
          if ( v17 )
          {
            v18 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v17, 4);
            objc_release(v16);
            v16 = v18;
          }
          v4 = v10;
          v6 = v38;
          objc_release(v17);
          goto LABEL_14;
        }
      }
      v9 = -[NSArray countByEnumeratingWithState:objects:count:](
             v7,
             "countByEnumeratingWithState:objects:count:",
             &v39,
             v43,
             16);
      if ( v9 )
        continue;
      break;
    }
    v16 = 0;
    v4 = v10;
    v6 = v38;
  }
  else
  {
    v16 = 0;
  }
LABEL_14:
  objc_release(v7);
  if ( byte_100804E10 == 1 )
  {
    v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v19, "log:format:", 3, CFSTR("proxy stream <%@> api direct => %@"), v20, v16);
    objc_release(v20);
    objc_release(v19);
  }
  if ( v16 )
  {
    v21 = (GCDAsyncSocket *)objc_retainAutoreleasedReturnValue(+[NSURL dlw_URLWithString:](&OBJC_CLASS___NSURL, "dlw_URLWithString:", v16));
    v22 = v21;
    if ( v21 && (v23 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket host](v21, "host")), objc_release(v23), v23) )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80000);
      v24 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket host](v22, "host"));
      -[DLWScriptStream setHost:](self, "setHost:", v24);
      objc_release(v24);
      -[DLWScriptStream setUrl:](self, "setUrl:", v16);
      v25 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket scheme](v22, "scheme"));
      v26 = (unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("https"));
      objc_release(v25);
      if ( v26 )
      {
        v27 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket port](v22, "port"));
        if ( v27 )
        {
          v28 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket port](v22, "port"));
          -[DLWScriptStream setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v28, "intValue"));
          objc_release(v28);
        }
        else
        {
          -[DLWScriptStream setPort:](self, "setPort:", 443);
        }
        objc_release(v27);
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x40000);
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFEFFFF);
      }
      else
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFBFFFF);
        v31 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket port](v22, "port"));
        if ( v31 )
        {
          v32 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket port](v22, "port"));
          -[DLWScriptStream setPort:](self, "setPort:", (unsigned __int16)objc_msgSend(v32, "intValue"));
          objc_release(v32);
        }
        else
        {
          -[DLWScriptStream setPort:](self, "setPort:", 80);
        }
        objc_release(v31);
      }
      v29 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket path](v22, "path"));
      v33 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket query](v22, "query"));
      objc_release(v33);
      if ( v33 )
      {
        v34 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket query](v22, "query"));
        v35 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket stringByAppendingFormat:](v29, "stringByAppendingFormat:", CFSTR("?%@"), v34));
        objc_release(v29);
        objc_release(v34);
        v29 = v35;
      }
      -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
      v36 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      v37 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      -[NSMutableData rewriteRequestWithHost:path:hop:](
        v36,
        "rewriteRequestWithHost:path:hop:",
        v37,
        v29,
        -[DLWScriptStream hasHopRequest](self, "hasHopRequest"));
      objc_release(v37);
      objc_release(v36);
      v30 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v30, -[DLWScriptStream port](self, "port"));
    }
    else
    {
      v29 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
      v30 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectNoneData](self, "rejectNoneData"));
      -[GCDAsyncSocket writeData:withTimeout:tag:](v29, "writeData:withTimeout:tag:", v30, -18, -1.0);
    }
    objc_release(v30);
  }
  else
  {
    v22 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    v29 = (GCDAsyncSocket *)objc_retainAutoreleasedReturnValue(-[DLWScriptStream reject200Data](self, "reject200Data"));
    -[GCDAsyncSocket writeData:withTimeout:tag:](v22, "writeData:withTimeout:tag:", v29, -18, -1.0);
  }
  objc_release(v29);
  objc_release(v22);
  objc_release(v6);
  objc_release(v16);
  objc_release(v4);
}
