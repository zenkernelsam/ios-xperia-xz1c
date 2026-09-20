// -[NSString escapeHTTPRewriteRuleField] @ 0x1001d4ec4
id __cdecl -[NSString escapeHTTPRewriteRuleField](NSString *self, SEL a2)
{
  NSCharacterSet *v3; // x20
  void *v4; // x21
  NSString *v5; // x19
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet characterSetWithCharactersInString:](
           &OBJC_CLASS___NSCharacterSet,
           "characterSetWithCharactersInString:",
           CFSTR(" \"\n")));
  v4 = -[NSString rangeOfCharacterFromSet:](self, "rangeOfCharacterFromSet:", v3);
  objc_release(v3);
  if ( v4 == (void *)0x7FFFFFFFFFFFFFFFLL )
  {
    v5 = objc_retain(self);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(
           -[NSString stringByReplacingOccurrencesOfString:withString:](
             self,
             "stringByReplacingOccurrencesOfString:withString:",
             CFSTR("\""),
             CFSTR("\"\"")));
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("\"%@\""), v6));
    objc_release(v6);
  }
  return objc_autoreleaseReturnValue(v5);
}
