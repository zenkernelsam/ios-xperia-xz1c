// -[DLWHTTP2ProxyResponse applyScriptMessage:] @ 0x1000f9394
void __cdecl -[DLWHTTP2ProxyResponse applyScriptMessage:](DLWHTTP2ProxyResponse *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x21
  NSString *v7; // x22

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "status") )
    -[DLWHTTP2ProxyResponse setStatusCode:](self, "setStatusCode:", objc_msgSend(v4, "status"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "headersMap"));
  -[DLWHTTP2ProxyMessage setHeaders:](self, "setHeaders:", v5);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "bodyData"));
  if ( objc_msgSend(v6, "length") )
  {
    if ( (unsigned int)objc_msgSend(v4, "requiresBody") )
    {
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("%lu"),
               objc_msgSend(v6, "length")));
      -[DLWHTTP2ProxyMessage setValue:forHTTPHeaderField:](
        self,
        "setValue:forHTTPHeaderField:",
        v7,
        CFSTR("content-length"));
      objc_release(v7);
    }
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", v6);
  }
  objc_release(v6);
  objc_release(v4);
}
