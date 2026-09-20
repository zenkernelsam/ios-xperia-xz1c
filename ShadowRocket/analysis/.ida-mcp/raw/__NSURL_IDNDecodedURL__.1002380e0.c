// +[NSURL IDNDecodedURL:] @ 0x1002380e0
id __cdecl +[NSURL IDNDecodedURL:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x21
  void *v5; // x20
  void *v6; // x22
  id v7; // x21
  id v8; // x0
  void *v9; // x22

  v3 = objc_retain(objc_retain(a3));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "componentsSeparatedByString:", CFSTR("://")));
  v5 = objc_msgSend(v4, "mutableCopy");
  objc_release(v4);
  v6 = v3;
  if ( (unsigned __int64)objc_msgSend(v5, "count") >= 2 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectAtIndexedSubscript:", 1));
    objc_release(v3);
  }
  v7 = objc_retainAutoreleasedReturnValue(+[NSURL IDNDecodedHostname:](&OBJC_CLASS___NSURL, "IDNDecodedHostname:", v6));
  objc_release(v6);
  if ( (unsigned __int64)objc_msgSend(v5, "count") < 2 )
  {
    v8 = objc_retain(v7);
  }
  else
  {
    objc_msgSend(v5, "setObject:atIndexedSubscript:", v7, 1);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "componentsJoinedByString:", CFSTR("://")));
  }
  v9 = v8;
  objc_release(v5);
  objc_release(v7);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v9);
}
