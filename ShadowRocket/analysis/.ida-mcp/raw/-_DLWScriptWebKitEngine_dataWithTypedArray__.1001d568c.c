// -[DLWScriptWebKitEngine dataWithTypedArray:] @ 0x1001d568c
id __cdecl -[DLWScriptWebKitEngine dataWithTypedArray:](DLWScriptWebKitEngine *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  NSData *v5; // x0
  __int64 v6; // x0
  NSData *v7; // x20

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSData);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
  {
    v5 = (NSData *)objc_retain(v3);
  }
  else
  {
    v6 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v3, v6) & 1) != 0 )
      v5 = (NSData *)objc_msgSend(
                       objc_alloc((Class)&OBJC_CLASS___NSData),
                       "initWithBase64EncodedString:options:",
                       v3,
                       0);
    else
      v5 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
  }
  v7 = v5;
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
