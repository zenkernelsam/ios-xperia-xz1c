// -[DLWSudokuBackend legacyHTTPMaskHeader] @ 0x100113130 size=0x238
id __cdecl -[DLWSudokuBackend legacyHTTPMaskHeader](DLWSudokuBackend *self, SEL a2)
{
  DLWSudokuConfig *v3; // x21
  DLWServer *v4; // x22
  void *v5; // x19
  DLWServer *v6; // x23
  id v7; // x24
  id v8; // x19
  DLWServer *v9; // x25
  NSString *v10; // x26
  __CFString *v11; // x21
  DLWSudokuConfig *v12; // x22
  NSString *v13; // x23
  NSUInteger v14; // x24
  DLWSudokuConfig *v15; // x20
  NSString *v16; // x22
  __CFString *v17; // x23
  NSString *v18; // x20
  NSData *v19; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v5 = (void *)-[DLWServer finalPort](v4, "finalPort");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v6, "finalHost"));
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(
           -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:](
             v3,
             "httpMaskHostHeaderWithPort:fallbackHost:",
             v5,
             v7));
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v9, "host"));
    v8 = objc_retainAutoreleasedReturnValue(
           -[DLWSudokuConfig httpMaskHostHeaderWithPort:fallbackHost:](
             v3,
             "httpMaskHostHeaderWithPort:fallbackHost:",
             v5,
             v10));
    objc_release(v10);
    objc_release(v9);
  }
  objc_release(v7);
  objc_release(v6);
  objc_release(v4);
  objc_release(v3);
  v11 = objc_retain(off_10071BB00[arc4random_uniform(4u)]);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskPathRoot](v12, "httpMaskPathRoot"));
  v14 = -[NSString length](v13, "length");
  objc_release(v13);
  objc_release(v12);
  if ( v14 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuConfig httpMaskPathRoot](v15, "httpMaskPathRoot"));
    v17 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingString:](v16, "stringByAppendingString:", v11));
    objc_release(v11);
    objc_release(v16);
    objc_release(v15);
    v11 = v17;
  }
  v18 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("POST %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: Mozilla/5.0 AppleWebKit/605.1.15 Safari/605.1.15\r\nAccept: */*\r\nConnection: keep-alive\r\nContent-Type: application/octet-stream\r\nContent-Length: %u\r\n\r\n"),
            v11,
            v8,
            arc4random_uniform(0x100000u) + 4096));
  v19 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v18, "dataUsingEncoding:", 4));
  objc_release(v18);
  objc_release(v11);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v19);
}