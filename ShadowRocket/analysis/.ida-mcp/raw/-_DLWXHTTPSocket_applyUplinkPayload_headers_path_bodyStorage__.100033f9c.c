// -[DLWXHTTPSocket applyUplinkPayload:headers:path:bodyStorage:] @ 0x100033f9c
void __cdecl -[DLWXHTTPSocket applyUplinkPayload:headers:path:bodyStorage:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id *a6)
{
  id v9; // x25
  id v10; // x20
  DLWXHTTPConfig *v11; // x19
  unsigned int v12; // w21
  DLWXHTTPConfig *v13; // x19
  __CFString *v14; // x0
  __CFString *v15; // x21
  __CFString *v16; // x23
  id v17; // x24
  DLWXHTTPConfig *v18; // x19
  __CFString *v19; // x0
  __CFString *v20; // x21
  __CFString *v21; // x25
  __int64 v22; // x27
  unsigned __int64 v23; // x26
  __int64 v24; // x28
  void *v25; // x21
  NSString *v26; // x19
  id v27; // [xsp+10h] [xbp-60h]
  id *v28; // [xsp+18h] [xbp-58h]

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  if ( objc_msgSend(v9, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v12 = -[DLWXHTTPConfig isPacketUp](v11, "isPacketUp");
    objc_release(v11);
    if ( v12 )
    {
      v28 = a6;
      v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](v13, "uplinkDataPlacement"));
      v15 = v14;
      if ( !v14 )
        v14 = CFSTR("auto");
      v16 = objc_retain(v14);
      objc_release(v15);
      objc_release(v13);
      if ( (unsigned int)-[__CFString isEqualToString:](v16, "isEqualToString:", CFSTR("auto")) )
      {
        objc_release(v16);
        v16 = CFSTR("body");
      }
      if ( ((unsigned int)-[__CFString isEqualToString:](v16, "isEqualToString:", CFSTR("body")) & 1) == 0 )
      {
        v27 = v9;
        v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket base64RawURLEncodedStringWithData:](self, "base64RawURLEncodedStringWithData:", v9));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataKey](v18, "uplinkDataKey"));
        v20 = v19;
        if ( !v19 )
          v19 = CFSTR("X-Data");
        v21 = objc_retain(v19);
        objc_release(v20);
        objc_release(v18);
        if ( objc_msgSend(v17, "length") )
        {
          v22 = 0;
          v23 = 0;
          while ( 1 )
          {
            v24 = -[DLWXHTTPSocket uplinkChunkSizeForPlacement:remaining:](
                    self,
                    "uplinkChunkSizeForPlacement:remaining:",
                    v16,
                    (char *)objc_msgSend(v17, "length") - v23);
            v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "substringWithRange:", v23, v24));
            if ( (unsigned int)-[__CFString isEqualToString:](v16, "isEqualToString:", CFSTR("cookie")) )
              break;
            if ( (unsigned int)-[__CFString isEqualToString:](v16, "isEqualToString:", CFSTR("header")) )
            {
              v26 = objc_retainAutoreleasedReturnValue(
                      +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("%@-%lu"),
                        v21,
                        v22));
              -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
                self,
                "addHeaderWithName:value:toHeaders:",
                v26,
                v25,
                v10);
              goto LABEL_16;
            }
LABEL_17:
            v23 += v24;
            ++v22;
            objc_release(v25);
            if ( v23 >= (unsigned __int64)objc_msgSend(v17, "length") )
              goto LABEL_18;
          }
          v26 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@_%lu"), v21, v22));
          -[DLWXHTTPSocket addCookieWithName:value:toHeaders:](
            self,
            "addCookieWithName:value:toHeaders:",
            v26,
            v25,
            v10);
LABEL_16:
          objc_release(v26);
          goto LABEL_17;
        }
LABEL_18:
        *v28 = 0;
        objc_release(v21);
        objc_release(v17);
        v9 = v27;
      }
      objc_release(v16);
    }
  }
  objc_release(v10);
  objc_release(v9);
}
