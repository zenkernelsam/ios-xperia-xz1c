// -[DLWTestStream generateRequestData] @ 0x1000539a8
id __cdecl -[DLWTestStream generateRequestData](DLWTestStream *self, SEL a2)
{
  NSURL *v3; // x21
  __CFString *v4; // x19
  NSURL *v5; // x20
  NSString *v6; // x22
  NSString *v7; // x21
  NSData *v8; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSURL path](v3, "path"));
  objc_release(v3);
  if ( !-[__CFString length](v4, "length") )
  {
    objc_release(v4);
    v4 = CFSTR("/");
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSURL host](v5, "host"));
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("HEAD %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: curl/7.64.1\r\nAccept: */*\r\n\r\n"),
           v4,
           v6));
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](v7, "dataUsingEncoding:", 4));
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
