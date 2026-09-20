// -[DLWXHTTPConfig generateSessionId] @ 0x100145fa4 size=0x18c
id __cdecl -[DLWXHTTPConfig generateSessionId](DLWXHTTPConfig *self, SEL a2)
{
  id v3; // x19
  NSUUID *v4; // x21
  NSUUID *v5; // x0
  NSUUID *v6; // x20
  DLWXHTTPRangeConfig *v7; // x21
  unsigned int v8; // w22
  void *v10; // x21
  _BYTE *v11; // x0
  _BYTE *v12; // x23
  _BYTE *v13; // x0
  _BYTE *v14; // x24
  __int64 v15; // x25

  v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig normalizedSessionTable](self, "normalizedSessionTable"));
  if ( !objc_msgSend(v3, "length") )
    goto LABEL_6;
  if ( !(unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("uuid")) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionLength](self, "sessionLength"));
    v8 = -[DLWXHTTPRangeConfig rand](v7, "rand");
    objc_release(v7);
    if ( v8 - 1025 > 0xFFFFFBFF )
    {
      v10 = objc_msgSend(v3, "lengthOfBytesUsingEncoding:", 4);
      v11 = objc_msgSend(objc_retainAutorelease(v3), "UTF8String");
      if ( v10 )
      {
        v12 = v11;
        if ( v11 )
        {
          v13 = malloc(v8);
          if ( v13 )
          {
            v14 = v13;
            v15 = 0;
            do
              v14[v15++] = v12[arc4random_uniform((uint32_t)v10)];
            while ( v8 != v15 );
            v4 = (NSUUID *)objc_msgSend(
                             objc_alloc((Class)&OBJC_CLASS___NSString),
                             "initWithBytesNoCopy:length:encoding:freeWhenDone:",
                             v14,
                             v8,
                             1,
                             1);
            if ( -[NSUUID length](v4, "length") )
              v5 = objc_retain(v4);
            else
              v5 = (NSUUID *)objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig randomHexSessionId](self, "randomHexSessionId"));
            goto LABEL_4;
          }
        }
      }
    }
LABEL_6:
    v6 = (NSUUID *)objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig randomHexSessionId](self, "randomHexSessionId"));
    goto LABEL_7;
  }
  v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
LABEL_4:
  v6 = v5;
  objc_release(v4);
LABEL_7:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}