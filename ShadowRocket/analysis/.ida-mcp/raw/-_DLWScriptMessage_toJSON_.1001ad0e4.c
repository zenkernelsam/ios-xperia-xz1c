// -[DLWScriptMessage toJSON] @ 0x1001ad0e4
id __cdecl -[DLWScriptMessage toJSON](DLWScriptMessage *self, SEL a2)
{
  objc_class *v3; // x0
  objc_property_t *v4; // x20
  NSMutableDictionary *v5; // x21
  unsigned __int64 i; // x27
  NSString *v7; // x24
  void *v8; // x25
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  void *v16; // x8
  void *v18; // [xsp+0h] [xbp-60h]
  unsigned int outCount; // [xsp+Ch] [xbp-54h] BYREF

  outCount = 0;
  v3 = (objc_class *)objc_opt_class(self);
  v4 = class_copyPropertyList(v3, &outCount);
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableDictionary dictionaryWithCapacity:](
           &OBJC_CLASS___NSMutableDictionary,
           "dictionaryWithCapacity:",
           outCount));
  if ( outCount )
  {
    for ( i = 0; i < outCount; ++i )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", property_getName(v4[i])));
      if ( !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("rawBody"))
        && !-[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("body64")) )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage valueForKey:](self, "valueForKey:", v7));
        if ( v8 )
        {
          v9 = objc_opt_class(&OBJC_CLASS___NSNumber);
          if ( (objc_opt_isKindOfClass(v8, v9) & 1) != 0
            || (v10 = objc_opt_class(&OBJC_CLASS___NSString), (objc_opt_isKindOfClass(v8, v10) & 1) != 0)
            || (v11 = objc_opt_class(&OBJC_CLASS___NSData), (objc_opt_isKindOfClass(v8, v11) & 1) != 0)
            || (v12 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v8, v12) & 1) != 0)
            || (v13 = objc_opt_class(&OBJC_CLASS___JSValue), (objc_opt_isKindOfClass(v8, v13) & 1) != 0)
            || (v14 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v8, v14) & 1) != 0) )
          {
            -[NSMutableDictionary setObject:forKey:](v5, "setObject:forKey:", v8, v7);
          }
          else
          {
            v15 = objc_opt_class(&OBJC_CLASS___DLWScriptMessage);
            if ( (objc_opt_isKindOfClass(v8, v15) & 1) != 0 )
            {
              v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "toJSON"));
              if ( v16 )
              {
                v18 = v16;
                -[NSMutableDictionary setObject:forKey:](v5, "setObject:forKey:", v16, v7);
                v16 = v18;
              }
              objc_release(v16);
            }
          }
        }
        objc_release(v8);
      }
      objc_release(v7);
    }
  }
  free(v4);
  return objc_autoreleaseReturnValue(v5);
}
