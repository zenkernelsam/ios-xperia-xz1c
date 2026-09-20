// -[DLWHTTP2RuleMatcher initWithRequest:queue:uuid:] @ 0x1000a7b78
DLWHTTP2RuleMatcher *__cdecl -[DLWHTTP2RuleMatcher initWithRequest:queue:uuid:](
        DLWHTTP2RuleMatcher *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWHTTP2RuleMatcher *v11; // x0
  DLWHTTP2RuleMatcher *v12; // x22
  NSNumber *v13; // x0
  NSNumber *streamId; // x8
  NSString *v15; // x0
  NSString *url; // x8
  NSString *v17; // x0
  NSString *host; // x8
  NSString *v19; // x0
  NSString *domain; // x8
  NSString *protocol; // x0
  void *v22; // x0
  void *v23; // x23
  char *v24; // x0
  char *v25; // x25
  void *v26; // x26
  NSString *v27; // x0
  NSString *v28; // x8
  __CFString *v29; // x0
  __CFString *v30; // x24
  __CFString *v31; // x1
  objc_super v33; // [xsp+0h] [xbp-50h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v33.receiver = self;
  v33.super_class = (Class)&OBJC_CLASS___DLWHTTP2RuleMatcher;
  v11 = -[DLWHTTP2RuleMatcher init](&v33, "init");
  v12 = v11;
  if ( v11 )
  {
    objc_storeStrong((id *)&v11->_queue, a4);
    objc_storeStrong((id *)&v12->_uuid, a5);
    v12->_startTime = CFAbsoluteTimeGetCurrent();
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uuid"));
    streamId = v12->_streamId;
    v12->_streamId = v13;
    objc_release(streamId);
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "fullURL"));
    url = v12->_url;
    v12->_url = v15;
    objc_release(url);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "authority"));
    host = v12->_host;
    v12->_host = v17;
    objc_release(host);
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "authority"));
    domain = v12->_domain;
    v12->_domain = v19;
    objc_release(domain);
    protocol = v12->_protocol;
    v12->_protocol = (NSString *)CFSTR("https");
    objc_release(protocol);
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "authority"));
    v23 = v22;
    if ( v22 )
    {
      v24 = (char *)objc_msgSend(v22, "rangeOfString:options:", CFSTR(":"), 4);
      if ( v24 == (char *)0x7FFFFFFFFFFFFFFFLL )
      {
        v12->_port = 443;
      }
      else
      {
        v25 = v24;
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "substringFromIndex:", v24 + 1));
        v12->_port = (unsigned __int16)objc_msgSend(v26, "intValue");
        objc_release(v26);
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "substringToIndex:", v25));
        v28 = v12->_host;
        v12->_host = v27;
        objc_release(v28);
        objc_storeStrong((id *)&v12->_domain, v12->_host);
      }
    }
    v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "userAgent"));
    v30 = v29;
    if ( v29 )
      v31 = v29;
    else
      v31 = CFSTR("tcp stream");
    objc_storeStrong((id *)&v12->_userAgent, v31);
    objc_release(v30);
    objc_release(v23);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
