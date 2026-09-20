// -[NSString escapeHTTPRewriteRuleValue] @ 0x1001d4f98
id __cdecl -[NSString escapeHTTPRewriteRuleValue](NSString *self, SEL a2)
{
  NSString *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(
         -[NSString stringByReplacingOccurrencesOfString:withString:](
           self,
           "stringByReplacingOccurrencesOfString:withString:",
           CFSTR("\""),
           CFSTR("\"\"")));
  v3 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("\"%@\""), v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
