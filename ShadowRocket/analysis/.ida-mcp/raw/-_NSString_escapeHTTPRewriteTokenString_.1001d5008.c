// -[NSString escapeHTTPRewriteTokenString] @ 0x1001d5008
id __cdecl -[NSString escapeHTTPRewriteTokenString](NSString *self, SEL a2)
{
  __CFString *v3; // x19
  NSCharacterSet *v4; // x20
  unsigned __int8 v5; // w21
  NSString *v6; // x20

  if ( !-[NSString length](self, "length") )
  {
    v3 = CFSTR("''");
    return objc_autoreleaseReturnValue(v3);
  }
  if ( !-[NSString isAlreadyEscapedHTTPRewriteTokenString](self, "isAlreadyEscapedHTTPRewriteTokenString") )
  {
    if ( !-[NSString hasPrefix:](self, "hasPrefix:", CFSTR("#"))
      && !-[NSString hasPrefix:](self, "hasPrefix:", CFSTR(";")) )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet whitespaceCharacterSet](&OBJC_CLASS___NSCharacterSet, "whitespaceCharacterSet"));
      if ( -[NSString rangeOfCharacterFromSet:](self, "rangeOfCharacterFromSet:", v4) == (void *)0x7FFFFFFFFFFFFFFFLL )
      {
        v5 = -[NSString containsString:](self, "containsString:", CFSTR("//"));
        objc_release(v4);
        if ( (v5 & 1) == 0 )
          goto LABEL_3;
      }
      else
      {
        objc_release(v4);
      }
    }
    v6 = objc_retainAutoreleasedReturnValue(
           -[NSString stringByReplacingOccurrencesOfString:withString:](
             self,
             "stringByReplacingOccurrencesOfString:withString:",
             CFSTR("'"),
             CFSTR("\\'")));
    v3 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("'%@'"), v6));
    objc_release(v6);
    return objc_autoreleaseReturnValue(v3);
  }
LABEL_3:
  v3 = objc_retain(self);
  return objc_autoreleaseReturnValue(v3);
}
