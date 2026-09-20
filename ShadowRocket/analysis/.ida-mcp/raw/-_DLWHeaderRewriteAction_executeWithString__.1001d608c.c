// -[DLWHeaderRewriteAction executeWithString:] @ 0x1001d608c
id __cdecl -[DLWHeaderRewriteAction executeWithString:](DLWHeaderRewriteAction *self, SEL a2, id a3)
{
  id v4; // x20
  NSRegularExpression *v5; // x21
  void *v6; // x22
  NSString *v7; // x19
  NSString *v8; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHeaderRewriteAction regex](self, "regex"));
  v6 = objc_msgSend(v4, "length");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHeaderRewriteAction value](self, "value"));
  v8 = objc_retainAutoreleasedReturnValue(
         -[NSRegularExpression stringByReplacingMatchesInString:options:range:withTemplate:](
           v5,
           "stringByReplacingMatchesInString:options:range:withTemplate:",
           v4,
           0,
           0,
           v6,
           v7));
  objc_release(v4);
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
