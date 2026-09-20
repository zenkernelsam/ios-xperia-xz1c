// -[DLWDNSTunnel DNSQueryDidQuery:number:] @ 0x1000e3ca4 size=0x498
void __cdecl -[DLWDNSTunnel DNSQueryDidQuery:number:](DLWDNSTunnel *self, SEL a2, id a3, int a4)
{
  id v6; // x19
  DLWLogger *v7; // x22
  void *v8; // x23
  NSMutableDictionary *v9; // x24
  void *v10; // x21
  void *v11; // x0
  void *v12; // x22
  __int64 v13; // x25
  void *i; // x26
  __int64 v15; // x23
  NSMutableDictionary *v16; // x24
  void *v17; // x23
  id v18; // x21
  void *v19; // x22
  void *v20; // x23
  void *v21; // x22
  void *v22; // x22
  void *v23; // x21
  void *v24; // x0
  void *v25; // x22
  char v26; // w26
  __int64 v27; // x27
  void *j; // x28
  __int64 v29; // x24
  NSMutableDictionary *v30; // x25
  void *v31; // x24
  NSMutableSet *v32; // x21
  void *v33; // x22
  __int128 v34; // [xsp+20h] [xbp-1E0h] BYREF
  __int128 v35; // [xsp+30h] [xbp-1D0h]
  __int128 v36; // [xsp+40h] [xbp-1C0h]
  __int128 v37; // [xsp+50h] [xbp-1B0h]
  __int128 v38; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v39; // [xsp+70h] [xbp-190h]
  __int128 v40; // [xsp+80h] [xbp-180h]
  __int128 v41; // [xsp+90h] [xbp-170h]
  _BYTE v42[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v43[128]; // [xsp+120h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_msgSend(v6, "queryId");
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("dns query <%u> did half timeout => %@ total => %ld"),
        v8,
        v6,
        -[NSMutableDictionary count](v9, "count"));
      objc_release(v9);
      objc_release(v7);
    }
    if ( (unsigned int)objc_msgSend(v6, "mdns") )
    {
      v40 = 0u;
      v41 = 0u;
      v38 = 0u;
      v39 = 0u;
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketIds"));
      v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v38, v43, 16);
      if ( v11 )
      {
        v12 = v11;
        v13 = *(_QWORD *)v39;
        do
        {
          for ( i = 0; i != v12; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v39 != v13 )
              objc_enumerationMutation(v10);
            v15 = *(_QWORD *)(*((_QWORD *)&v38 + 1) + 8LL * (_QWORD)i);
            v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
            v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v15));
            objc_release(v16);
            objc_msgSend(v17, "flushQueryId:otherId:", objc_msgSend(v6, "queryId"), objc_msgSend(v6, "upstreamOtherId"));
            objc_release(v17);
          }
          v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v38, v43, 16);
        }
        while ( v12 );
      }
      objc_release(v10);
      if ( (unsigned int)objc_msgSend(v6, "isActive") )
      {
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "header"));
        if ( objc_msgSend(v18, "length") )
        {
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "payload"));
          v20 = objc_msgSend(v19, "length");
          objc_release(v19);
          objc_release(v18);
          if ( !v20 )
          {
LABEL_38:
            objc_msgSend(v6, "close");
            goto LABEL_39;
          }
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "payload"));
          v18 = objc_retainAutoreleasedReturnValue(
                  -[DLWDNSTunnel recordWithData:domain:ttl:queryId:](
                    self,
                    "recordWithData:domain:ttl:queryId:",
                    v21,
                    0,
                    0,
                    objc_msgSend(v6, "otherId")));
          objc_release(v21);
          v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "header"));
          -[DLWDNSTunnel writePacket:answer:](self, "writePacket:answer:", v22, v18);
          objc_release(v22);
        }
        objc_release(v18);
        goto LABEL_38;
      }
    }
    else if ( (a4 & 0xFFFFFFFD) == 1 )
    {
      v36 = 0u;
      v37 = 0u;
      v34 = 0u;
      v35 = 0u;
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketIds"));
      v24 = objc_msgSend(v23, "countByEnumeratingWithState:objects:count:", &v34, v42, 16);
      if ( v24 )
      {
        v25 = v24;
        v26 = 0;
        v27 = *(_QWORD *)v35;
        do
        {
          for ( j = 0; j != v25; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v35 != v27 )
              objc_enumerationMutation(v23);
            v29 = *(_QWORD *)(*((_QWORD *)&v34 + 1) + 8LL * (_QWORD)j);
            v30 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
            v31 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v30, "objectForKeyedSubscript:", v29));
            objc_release(v30);
            if ( v31 )
            {
              if ( -[DLWDNSTunnel fallbackTransportsForQuery:socket:](
                     self,
                     "fallbackTransportsForQuery:socket:",
                     v6,
                     v31) )
              {
                v26 = 1;
              }
              else if ( ((unsigned int)objc_msgSend(v6, "fallback") & 1) == 0
                     && (unsigned int)objc_msgSend(
                                        v31,
                                        "supportsRetryForQueryId:otherId:",
                                        objc_msgSend(v6, "queryId"),
                                        objc_msgSend(v6, "upstreamOtherId")) )
              {
                objc_msgSend(v6, "writeTo:type:", v31, CFSTR("again"));
              }
            }
            objc_release(v31);
          }
          v25 = objc_msgSend(v23, "countByEnumeratingWithState:objects:count:", &v34, v42, 16);
        }
        while ( v25 );
        objc_release(v23);
        if ( (v26 & 1) != 0 )
        {
          objc_msgSend(v6, "delay");
          goto LABEL_39;
        }
      }
      else
      {
        objc_release(v23);
      }
      if ( (unsigned int)objc_msgSend(v6, "fallback") )
        goto LABEL_38;
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v6, "fallback") )
        goto LABEL_38;
      v32 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
      v33 = -[NSMutableSet count](v32, "count");
      objc_release(v32);
      if ( v33 )
        -[DLWDNSTunnel sendDNSQuery:type:](self, "sendDNSQuery:type:", v6, 3);
    }
  }
LABEL_39:
  objc_release(v6);
}