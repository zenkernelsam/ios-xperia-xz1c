// -[DLWProxyStream parseDirectResponse:] @ 0x100192cfc
void __cdecl -[DLWProxyStream parseDirectResponse:](DLWProxyStream *self, SEL a2, id a3)
{
  CFDataRef v4; // x20
  __CFHTTPMessage *messageRef; // x21
  CFStringRef v6; // x0
  __CFString *v7; // x21
  DLWLogger *v8; // x22
  NSNumber *v9; // x23
  NSString *v10; // x22
  const char *v11; // x23
  size_t v12; // x0
  __int64 v13; // x8
  __int64 v14; // x9
  __CFString *v15; // x22
  __int64 v16; // x22
  NSString *v17; // x24
  NSString *v18; // x23
  DLWLogger *v19; // x21
  NSNumber *v20; // x24
  void *v21; // x21
  void *v22; // x23
  __CFString *v23; // x22
  CFDataRef v24; // x21
  __int128 v25; // [xsp+10h] [xbp-60h] BYREF
  __int128 v26; // [xsp+20h] [xbp-50h]

  v4 = (CFDataRef)objc_retain(a3);
  messageRef = self->messageRef;
  if ( !messageRef )
  {
    messageRef = CFHTTPMessageCreateEmpty(kCFAllocatorDefault, 0);
    self->messageRef = messageRef;
  }
  CFHTTPMessageAppendBytes(
    messageRef,
    (const UInt8 *)-[__CFData bytes](objc_retainAutorelease(v4), "bytes"),
    (CFIndex)-[__CFData length](v4, "length"));
  if ( CFHTTPMessageIsHeaderComplete(self->messageRef) )
  {
    v6 = CFHTTPMessageCopyHeaderFieldValue(self->messageRef, CFSTR("Location"));
    if ( v6 )
    {
      v7 = (__CFString *)v6;
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("proxy stream <%@> api direct location => %@"), v9, v7);
        objc_release(v9);
        objc_release(v8);
      }
      if ( (unsigned int)-[__CFString hasPrefix:](v7, "hasPrefix:", CFSTR("/")) )
      {
        v25 = 0u;
        v26 = 0u;
        v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v11 = -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String");
        objc_release(v10);
        v12 = strlen(v11);
        urlparse_parse_url(v11, v12, 0, &v25);
        if ( (v25 & 8) != 0 )
        {
          v16 = (unsigned __int16)v26;
        }
        else
        {
          if ( (v25 & 4) != 0 )
          {
            v13 = WORD6(v25);
            v14 = HIWORD(v25);
          }
          else
          {
            v13 = WORD4(v25);
            v14 = WORD5(v25);
          }
          v16 = v14 + v13;
        }
        v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v18 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v17, "substringToIndex:", v16));
        objc_release(v17);
        v15 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingString:](v18, "stringByAppendingString:", v7));
        objc_release(v7);
        if ( byte_100804E10 == 1 )
        {
          v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v19,
            "log:format:",
            3,
            CFSTR("proxy stream <%@> api direct full location => %@"),
            v20,
            v15);
          objc_release(v20);
          objc_release(v19);
        }
        objc_release(v18);
      }
      else
      {
        v15 = v7;
      }
      v21 = objc_retainAutoreleasedReturnValue(-[__CFString dataUsingEncoding:](v15, "dataUsingEncoding:", 4));
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "base64EncodedStringWithOptions:", 0));
      objc_release(v15);
      v23 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("/api/direct?url=%@"),
                v22));
      objc_release(v22);
      CFHTTPMessageSetHeaderFieldValue(self->messageRef, CFSTR("Location"), v23);
      objc_release(v21);
      objc_release(v23);
    }
    v24 = CFHTTPMessageCopySerializedMessage(self->messageRef);
    objc_release(v4);
    CFRelease(self->messageRef);
    self->messageRef = 0;
    -[DLWProxyStream writeLocalWithData:](self, "writeLocalWithData:", v24);
    v4 = v24;
  }
  objc_release(v4);
}
