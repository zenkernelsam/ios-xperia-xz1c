// -[NSString isAlreadyEscapedHTTPRewriteTokenString] @ 0x1001d513c
bool __cdecl -[NSString isAlreadyEscapedHTTPRewriteTokenString](NSString *self, SEL a2)
{
  unsigned int v3; // w19
  bool v4; // w20
  NSString *v5; // x21
  unsigned __int64 v6; // x23
  unsigned int v7; // w0
  unsigned __int64 v8; // x22

  if ( -[NSString length](self, "length") < 2 )
    return 0;
  v3 = -[NSString characterAtIndex:](self, "characterAtIndex:", 0);
  if ( v3 != -[NSString characterAtIndex:](self, "characterAtIndex:", (char *)-[NSString length](self, "length") - 1)
    || v3 != 39 && v3 != 34 )
  {
    return 0;
  }
  v4 = 1;
  v5 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](self, "substringWithRange:", 1, (char *)-[NSString length](self, "length") - 2));
  if ( -[NSString length](v5, "length") )
  {
    v6 = 0;
    do
    {
      v7 = -[NSString characterAtIndex:](v5, "characterAtIndex:", v6);
      v4 = v7 != v3;
      if ( v7 == v3 )
        break;
      v8 = v6 + 1;
      if ( v7 == 92
        && v8 < -[NSString length](v5, "length")
        && -[NSString characterAtIndex:](v5, "characterAtIndex:", v6 + 1) == v3 )
      {
        v8 = v6 + 2;
      }
      v6 = v8;
    }
    while ( v8 < -[NSString length](v5, "length") );
  }
  objc_release(v5);
  return v4;
}
