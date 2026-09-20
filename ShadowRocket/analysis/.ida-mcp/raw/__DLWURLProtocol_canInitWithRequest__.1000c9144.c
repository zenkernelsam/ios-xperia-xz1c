// +[DLWURLProtocol canInitWithRequest:] @ 0x1000c9144
bool __cdecl +[DLWURLProtocol canInitWithRequest:](id a1, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x20
  bool v5; // w21
  void *v6; // x21
  void *v7; // x22
  void *v8; // x20
  id v9; // x21

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSURLProtocol propertyForKey:inRequest:](
           &OBJC_CLASS___NSURLProtocol,
           "propertyForKey:inRequest:",
           CFSTR("kDLWURLProtocolHandledKey"),
           v3));
  objc_release(v4);
  if ( v4 )
  {
    v5 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "URL"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "scheme"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lowercaseString"));
    objc_release(v7);
    objc_release(v6);
    if ( ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("http")) & 1) != 0
      || (unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("https")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSURLProtocol propertyForKey:inRequest:](
               &OBJC_CLASS___NSURLProtocol,
               "propertyForKey:inRequest:",
               CFSTR("kDLWURLProtocolResolvedIPKey"),
               v3));
      objc_release(v9);
      v5 = v9 != 0;
    }
    else
    {
      v5 = 0;
    }
    objc_release(v8);
  }
  objc_release(v3);
  return v5;
}
