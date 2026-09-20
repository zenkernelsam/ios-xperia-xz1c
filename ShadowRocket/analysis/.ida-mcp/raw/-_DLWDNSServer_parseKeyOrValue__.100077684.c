// -[DLWDNSServer parseKeyOrValue:] @ 0x100077684
id __cdecl -[DLWDNSServer parseKeyOrValue:](DLWDNSServer *self, SEL a2, id a3)
{
  id v3; // x20
  NSCharacterSet *v4; // x21
  void *v5; // x19
  void *v6; // x20
  void *v7; // x21

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet whitespaceCharacterSet](&OBJC_CLASS___NSCharacterSet, "whitespaceCharacterSet"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByTrimmingCharactersInSet:", v4));
  objc_release(v3);
  objc_release(v4);
  if ( objc_msgSend(v5, "rangeOfString:options:", CFSTR("%[0-9a-fA-F]{2}"), 1024) == (void *)0x7FFFFFFFFFFFFFFFLL
    && objc_msgSend(v5, "rangeOfString:", CFSTR("+")) == (void *)0x7FFFFFFFFFFFFFFFLL )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "lowercaseString"));
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByRemovingPercentEncoding"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lowercaseString"));
    objc_release(v7);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
