// -[DLWHTTPRewriteRule executeMockAction:message:] @ 0x1001d7cd8
void __cdecl -[DLWHTTPRewriteRule executeMockAction:message:](DLWHTTPRewriteRule *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  void *v7; // x21
  id v8; // x20
  void *v9; // x21
  void *v10; // x0
  NSString *v11; // x22
  void *v12; // x23
  void **v13; // [xsp+8h] [xbp-58h] BYREF
  __int64 v14; // [xsp+10h] [xbp-50h]
  __int64 (__fastcall *v15)(); // [xsp+18h] [xbp-48h]
  void *v16; // [xsp+20h] [xbp-40h]
  id v17; // [xsp+28h] [xbp-38h]

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  objc_msgSend(v6, "responseWithStatusCode:", (int)objc_msgSend(v5, "statusCode"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headers"));
  v13 = _NSConcreteStackBlock;
  v14 = 3254779904LL;
  v15 = sub_1001D7E64;
  v16 = &unk_100718398;
  v8 = objc_retain(v6);
  v17 = v8;
  objc_msgSend(v7, "enumerateKeysAndObjectsUsingBlock:", &v13);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "data"));
  v10 = objc_msgSend(v9, "length");
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%lu"),
            v10,
            v13,
            v14,
            v15,
            v16));
  objc_msgSend(v8, "setHeaderField:value:", CFSTR("Content-Length"), v11);
  if ( ((unsigned int)objc_msgSend(v8, "hasHeaderField:", CFSTR("Content-Type")) & 1) == 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "contentType"));
    objc_msgSend(v8, "addHeaderField:value:", CFSTR("Content-Type"), v12);
    objc_release(v12);
  }
  objc_msgSend(v8, "setBody:", v9);
  objc_release(v11);
  objc_release(v9);
  objc_release(v17);
  objc_release(v8);
  objc_release(v5);
}
