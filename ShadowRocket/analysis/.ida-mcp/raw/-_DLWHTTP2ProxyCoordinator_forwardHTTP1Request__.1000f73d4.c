// -[DLWHTTP2ProxyCoordinator forwardHTTP1Request:] @ 0x1000f73d4
void __cdecl -[DLWHTTP2ProxyCoordinator forwardHTTP1Request:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2UpstreamConnection *v5; // x22
  void *v6; // x21
  NSNumber *v7; // x22
  NSMutableDictionary *remoteStreamIds; // x23
  NSNumber *v9; // x24
  __CFString *v10; // x0
  __CFString *v11; // x23
  __CFString *v12; // x22
  char *v13; // x0
  unsigned __int16 v14; // w23
  char *v15; // x24
  void *v16; // x25
  __CFString *v17; // x24
  NSMutableDictionary *v18; // x24
  NSNumber *v19; // x25
  DLWHTTP2UpstreamConnection *v20; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  v6 = (void *)-[DLWHTTP2UpstreamConnection createStreamId](v5, "createStreamId");
  objc_release(v5);
  objc_msgSend(v4, "setRemoteStreamId:", v6);
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
  remoteStreamIds = self->_remoteStreamIds;
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
  -[NSMutableDictionary setObject:forKeyedSubscript:](remoteStreamIds, "setObject:forKeyedSubscript:", v7, v9);
  objc_release(v9);
  objc_release(v7);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "authority"));
  v11 = v10;
  if ( !v10 )
    v10 = &stru_100735290;
  v12 = objc_retain(v10);
  objc_release(v11);
  v13 = (char *)-[__CFString rangeOfString:options:](v12, "rangeOfString:options:", CFSTR(":"), 4);
  if ( v13 == (char *)0x7FFFFFFFFFFFFFFFLL )
  {
    v14 = 443;
  }
  else
  {
    v15 = v13;
    v16 = objc_retainAutoreleasedReturnValue(-[__CFString substringFromIndex:](v12, "substringFromIndex:", v13 + 1));
    v14 = (unsigned __int16)objc_msgSend(v16, "intValue");
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[__CFString substringToIndex:](v12, "substringToIndex:", v15));
    objc_release(v12);
    v12 = v17;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
  v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "clientStreamId")));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v18, "setObject:forKeyedSubscript:", v4, v19);
  objc_release(v19);
  objc_release(v18);
  v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  -[DLWHTTP2UpstreamConnection connectStream:toHost:port:](v20, "connectStream:toHost:port:", v6, v12, v14);
  objc_release(v20);
  objc_release(v12);
  objc_release(v4);
}
