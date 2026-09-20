// +[NSURL IDNDecodedHostname:] @ 0x100237e84
id __cdecl +[NSURL IDNDecodedHostname:](id a1, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  char *v6; // x23
  void *v7; // x22
  unsigned int v8; // w27
  char *i; // x24
  void *v10; // x25
  void *v11; // x26
  id v12; // x0
  void *v13; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR(".")));
  v6 = (char *)objc_msgSend(v5, "count");
  v7 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSMutableArray), "initWithCapacity:", v6);
  if ( !v6 )
    goto LABEL_9;
  LOBYTE(v8) = 0;
  for ( i = 0; i != v6; ++i )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectAtIndexedSubscript:", i));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "_punycodeDecode:", v10));
    if ( (v8 & 1) != 0 )
      v8 = 1;
    else
      v8 = (unsigned int)objc_msgSend(v10, "isEqualToString:", v11) ^ 1;
    objc_msgSend(v7, "addObject:", v11);
    objc_release(v11);
    objc_release(v10);
  }
  if ( v8 )
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "componentsJoinedByString:", CFSTR(".")));
  else
LABEL_9:
    v12 = objc_retain(v4);
  v13 = v12;
  objc_release(v7);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v13);
}
