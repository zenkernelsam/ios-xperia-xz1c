// -[FMDatabase bindObject:toColumn:inStatement:] @ 0x10023926c
int __cdecl -[FMDatabase bindObject:toColumn:inStatement:](FMDatabase *self, SEL a2, id a3, int a4, sqlite3_stmt *a5)
{
  NSNull *v8; // x19
  NSNull *v9; // x23
  const char *v10; // x0
  const char *v11; // x22
  int v12; // w0
  int v13; // w20
  id v15; // x0
  _BYTE *v16; // x0
  _BYTE *v17; // x0
  _BYTE *v18; // x0
  _BYTE *v19; // x0
  _BYTE *v20; // x0
  _BYTE *v21; // x0
  _BYTE *v22; // x0
  _BYTE *v23; // x0
  _BYTE *v24; // x0
  _BYTE *v25; // x0
  _BYTE *v26; // x0
  _BYTE *v27; // x0
  _BYTE *v28; // x0
  void *v29; // x22
  double v30; // d0
  int v31; // w0
  sqlite3_int64 v32; // x2
  void *v33; // x0
  float v34; // s0

  v8 = (NSNull *)objc_retain(a3);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
    objc_release(v9);
    if ( v9 != v8 )
    {
      if ( (unsigned int)-[NSNull isKindOfClass:](v8, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class")) )
      {
        v10 = (const char *)-[NSNull bytes](objc_retainAutorelease(v8), "bytes");
        if ( v10 )
          v11 = v10;
        else
          v11 = "";
        v12 = sqlite3_bind_blob(
                a5,
                a4,
                v11,
                (int)-[NSNull length](v8, "length"),
                (void (__cdecl *)(void *))0xFFFFFFFFFFFFFFFFLL);
        goto LABEL_9;
      }
      if ( (unsigned int)-[NSNull isKindOfClass:](v8, "isKindOfClass:", +[NSDate class](&OBJC_CLASS___NSDate, "class")) )
      {
        if ( -[FMDatabase hasDateFormatter](self, "hasDateFormatter") )
        {
          v15 = objc_retainAutoreleasedReturnValue(-[FMDatabase stringFromDate:](self, "stringFromDate:", v8));
LABEL_42:
          v29 = v15;
          v13 = sqlite3_bind_text(
                  a5,
                  a4,
                  (const char *)objc_msgSend(objc_retainAutorelease(v15), "UTF8String"),
                  -1,
                  (void (__cdecl *)(void *))0xFFFFFFFFFFFFFFFFLL);
          objc_release(v29);
          goto LABEL_10;
        }
        -[NSNull timeIntervalSince1970](v8, "timeIntervalSince1970");
        goto LABEL_44;
      }
      if ( !(unsigned int)-[NSNull isKindOfClass:](
                            v8,
                            "isKindOfClass:",
                            +[NSNumber class](&OBJC_CLASS___NSNumber, "class")) )
      {
LABEL_41:
        v15 = objc_retainAutoreleasedReturnValue(-[NSNull description](v8, "description"));
        goto LABEL_42;
      }
      v16 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
      if ( *v16 != 99 || v16[1] )
      {
        v17 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
        if ( *v17 == 67 && !v17[1] )
        {
          v31 = (unsigned int)-[NSNull unsignedCharValue](v8, "unsignedCharValue");
          goto LABEL_50;
        }
        v18 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
        if ( *v18 == 115 && !v18[1] )
        {
          v31 = (unsigned int)-[NSNull shortValue](v8, "shortValue");
          goto LABEL_50;
        }
        v19 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
        if ( *v19 == 83 && !v19[1] )
        {
          v31 = (unsigned int)-[NSNull unsignedShortValue](v8, "unsignedShortValue");
          goto LABEL_50;
        }
        v20 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
        if ( *v20 == 105 && !v20[1] )
        {
          v31 = (unsigned int)-[NSNull intValue](v8, "intValue");
          goto LABEL_50;
        }
        v21 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
        if ( *v21 == 73 && !v21[1] )
        {
          v32 = (unsigned int)-[NSNull unsignedIntValue](v8, "unsignedIntValue");
        }
        else
        {
          v22 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
          if ( *v22 == 113 && !v22[1] )
          {
            v33 = -[NSNull longValue](v8, "longValue");
          }
          else
          {
            v23 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
            if ( *v23 == 81 && !v23[1] )
            {
              v33 = -[NSNull unsignedLongValue](v8, "unsignedLongValue");
            }
            else
            {
              v24 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
              if ( *v24 == 113 && !v24[1] )
              {
                v33 = -[NSNull longLongValue](v8, "longLongValue");
              }
              else
              {
                v25 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
                if ( *v25 != 81 || v25[1] )
                {
                  v26 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
                  if ( *v26 == 102 && !v26[1] )
                  {
                    -[NSNull floatValue](v8, "floatValue");
                    v30 = v34;
                  }
                  else
                  {
                    v27 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
                    if ( *v27 != 100 || v27[1] )
                    {
                      v28 = -[NSNull objCType](objc_retainAutorelease(v8), "objCType");
                      if ( *v28 != 66 || v28[1] )
                        goto LABEL_41;
                      v31 = (unsigned int)-[NSNull boolValue](v8, "boolValue");
LABEL_50:
                      v12 = sqlite3_bind_int(a5, a4, v31);
                      goto LABEL_9;
                    }
                    -[NSNull doubleValue](v8, "doubleValue");
                  }
LABEL_44:
                  v12 = sqlite3_bind_double(a5, a4, v30);
                  goto LABEL_9;
                }
                v33 = -[NSNull unsignedLongLongValue](v8, "unsignedLongLongValue");
              }
            }
          }
          v32 = (sqlite3_int64)v33;
        }
        v12 = sqlite3_bind_int64(a5, a4, v32);
        goto LABEL_9;
      }
      v31 = (unsigned int)-[NSNull charValue](v8, "charValue");
      goto LABEL_50;
    }
  }
  v12 = sqlite3_bind_null(a5, a4);
LABEL_9:
  v13 = v12;
LABEL_10:
  objc_release(v8);
  return v13;
}
