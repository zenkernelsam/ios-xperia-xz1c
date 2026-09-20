// -[DLWHTTP2ScriptHandler earlyResponseForRequest:scriptResult:] @ 0x10003c988
id __cdecl -[DLWHTTP2ScriptHandler earlyResponseForRequest:scriptResult:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x20
  id v6; // x21
  DLWHTTP2ProxyResponse *v7; // x19
  void *v8; // x22
  void *v9; // x22
  void *v10; // x21
  NSString *v11; // x20

  v5 = objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2ProxyResponse);
  -[DLWHTTP2ProxyMessage setClientStreamId:](v7, "setClientStreamId:", objc_msgSend(v6, "clientStreamId"));
  -[DLWHTTP2ProxyMessage setRemoteStreamId:](v7, "setRemoteStreamId:", objc_msgSend(v6, "remoteStreamId"));
  -[DLWHTTP2ProxyMessage setEndStream:](v7, "setEndStream:", 1);
  -[DLWHTTP2ProxyResponse setStatusCode:](v7, "setStatusCode:", objc_msgSend(v5, "status"));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headersMap"));
  -[DLWHTTP2ProxyMessage setHeaders:](v7, "setHeaders:", v8);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
  objc_release(v6);
  -[DLWHTTP2ProxyMessage setUuid:](v7, "setUuid:", v9);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "bodyData"));
  objc_release(v5);
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%lu"),
            objc_msgSend(v10, "length")));
  -[DLWHTTP2ProxyMessage setValue:forHTTPHeaderField:](v7, "setValue:forHTTPHeaderField:", v11, CFSTR("content-length"));
  -[DLWHTTP2ProxyMessage setBody:](v7, "setBody:", v10);
  objc_release(v11);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v7);
}
