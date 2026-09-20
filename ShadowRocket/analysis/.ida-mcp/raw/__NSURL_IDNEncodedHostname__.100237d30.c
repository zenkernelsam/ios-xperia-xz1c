// +[NSURL IDNEncodedHostname:] @ 0x100237d30
id __cdecl +[NSURL IDNEncodedHostname:](id a1, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  void *v6; // x21
  void *v7; // x22
  char *v8; // x0
  char *v9; // x23
  char *i; // x24
  void *v11; // x25
  void *v12; // x26
  void *v13; // x27

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "canBeConvertedToEncoding:", 1) )
  {
    v5 = objc_retain(v4);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "componentsSeparatedByString:", CFSTR(".")));
    v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    v8 = (char *)objc_msgSend(v6, "count");
    if ( v8 )
    {
      v9 = v8;
      for ( i = 0; i != v9; ++i )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectAtIndexedSubscript:", i));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "precomposedStringWithCompatibilityMapping"));
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "_punycodeEncode:", v12));
        objc_msgSend(v7, "addObject:", v13);
        objc_release(v13);
        objc_release(v12);
        objc_release(v11);
      }
    }
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "componentsJoinedByString:", CFSTR(".")));
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
