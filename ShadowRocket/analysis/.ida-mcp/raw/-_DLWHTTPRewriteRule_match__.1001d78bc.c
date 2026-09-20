// -[DLWHTTPRewriteRule match:] @ 0x1001d78bc
bool __cdecl -[DLWHTTPRewriteRule match:](DLWHTTPRewriteRule *self, SEL a2, id a3)
{
  bool result; // w0
  NSRegularExpression *regex; // x19
  id v6; // x20
  void *v7; // x19

  result = 0;
  if ( a3 )
  {
    regex = self->_regex;
    if ( regex )
    {
      v6 = objc_retain(a3);
      v7 = -[NSRegularExpression rangeOfFirstMatchInString:options:range:](
             regex,
             "rangeOfFirstMatchInString:options:range:",
             v6,
             0,
             0,
             objc_msgSend(v6, "length"));
      objc_release(v6);
      return v7 != (void *)0x7FFFFFFFFFFFFFFFLL;
    }
  }
  return result;
}
