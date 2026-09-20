// -[DLWOpenConnectSocket xmlEscapedString:] @ 0x100120390
id __cdecl -[DLWOpenConnectSocket xmlEscapedString:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  __CFString *v5; // x20

  v3 = objc_retain(a3);
  v4 = v3;
  if ( v3 && objc_msgSend(v3, "length") )
  {
    v5 = (__CFString *)objc_msgSend(v4, "mutableCopy");
    -[__CFString replaceOccurrencesOfString:withString:options:range:](
      v5,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("&"),
      CFSTR("&amp;"),
      0,
      0,
      -[__CFString length](v5, "length"));
    -[__CFString replaceOccurrencesOfString:withString:options:range:](
      v5,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("<"),
      CFSTR("&lt;"),
      0,
      0,
      -[__CFString length](v5, "length"));
    -[__CFString replaceOccurrencesOfString:withString:options:range:](
      v5,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR(">"),
      CFSTR("&gt;"),
      0,
      0,
      -[__CFString length](v5, "length"));
    -[__CFString replaceOccurrencesOfString:withString:options:range:](
      v5,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("\""),
      CFSTR("&quot;"),
      0,
      0,
      -[__CFString length](v5, "length"));
    -[__CFString replaceOccurrencesOfString:withString:options:range:](
      v5,
      "replaceOccurrencesOfString:withString:options:range:",
      CFSTR("'"),
      CFSTR("&apos;"),
      0,
      0,
      -[__CFString length](v5, "length"));
  }
  else
  {
    v5 = &stru_100735290;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
