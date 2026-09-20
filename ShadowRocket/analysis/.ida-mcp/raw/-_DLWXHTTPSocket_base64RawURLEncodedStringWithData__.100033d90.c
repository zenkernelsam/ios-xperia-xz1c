// -[DLWXHTTPSocket base64RawURLEncodedStringWithData:] @ 0x100033d90
id __cdecl -[DLWXHTTPSocket base64RawURLEncodedStringWithData:](DLWXHTTPSocket *self, SEL a2, id a3)
{
  void *v3; // x20
  void *v4; // x21
  void *v5; // x19
  void *v6; // x21

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "base64EncodedStringWithOptions:", 0));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("+"), CFSTR("-")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByReplacingOccurrencesOfString:withString:", CFSTR("/"), CFSTR("_")));
  objc_release(v3);
  objc_release(v4);
  if ( (unsigned int)objc_msgSend(v5, "hasSuffix:", CFSTR("=")) )
  {
    do
    {
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringToIndex:", (char *)objc_msgSend(v5, "length") - 1));
      objc_release(v5);
      v5 = v6;
    }
    while ( ((unsigned int)objc_msgSend(v6, "hasSuffix:", CFSTR("=")) & 1) != 0 );
  }
  else
  {
    v6 = v5;
  }
  return objc_autoreleaseReturnValue(v6);
}
