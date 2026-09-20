// -[NSObject log_fastEnumerationDescriptionWithIndent:] @ 0x1001260d4
id __cdecl -[NSObject log_fastEnumerationDescriptionWithIndent:](NSObject *self, SEL a2, unsigned __int64 a3)
{
  void *v5; // x19
  void *v6; // x21
  void *v7; // x21
  NSObject *v8; // x22
  void *v9; // x0
  void *v10; // x24
  __int64 v11; // x23
  __int64 v12; // x26
  void *i; // x25
  void *v14; // x0
  void *v15; // x28
  __int64 v17; // [xsp+8h] [xbp-128h]
  __int128 v18; // [xsp+10h] [xbp-120h] BYREF
  __int128 v19; // [xsp+20h] [xbp-110h]
  __int128 v20; // [xsp+30h] [xbp-100h]
  __int128 v21; // [xsp+40h] [xbp-F0h]
  _BYTE v22[128]; // [xsp+50h] [xbp-E0h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  if ( a3 )
  {
    v6 = calloc(1u, a3 + 1);
    memset(v6, 9, a3);
    v7 = objc_msgSend(
           objc_alloc((Class)&OBJC_CLASS___NSString),
           "initWithBytesNoCopy:length:encoding:freeWhenDone:",
           v6,
           a3,
           4,
           1);
  }
  else
  {
    v7 = 0;
  }
  objc_msgSend(v5, "appendString:", CFSTR("[\n"));
  v8 = objc_retain(self);
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v9 = -[NSObject countByEnumeratingWithState:objects:count:](
         v8,
         "countByEnumeratingWithState:objects:count:",
         &v18,
         v22,
         16);
  if ( v9 )
  {
    v10 = v9;
    v11 = 0;
    v12 = *(_QWORD *)v19;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v19 != v12 )
          objc_enumerationMutation(v8);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)i), "logDescriptionWithIndent:", a3 + 1));
        v15 = v14;
        if ( (void *)-v11 == i )
        {
          if ( a3 )
            objc_msgSend(v5, "appendFormat:", CFSTR("%@\t%@"), v7, v14);
          else
            objc_msgSend(v5, "appendFormat:", CFSTR("\t%@"), v14, v17);
        }
        else if ( a3 )
        {
          objc_msgSend(v5, "appendFormat:", CFSTR(",\n%@\t%@"), v7, v14);
        }
        else
        {
          objc_msgSend(v5, "appendFormat:", CFSTR(",\n\t%@"), v14, v17);
        }
        objc_release(v15);
      }
      v11 += (__int64)v10;
      v10 = -[NSObject countByEnumeratingWithState:objects:count:](
              v8,
              "countByEnumeratingWithState:objects:count:",
              &v18,
              v22,
              16);
    }
    while ( v10 );
  }
  if ( a3 )
    objc_msgSend(v5, "appendFormat:", CFSTR("\n%@]"), v7);
  else
    objc_msgSend(v5, "appendString:", CFSTR("\n]"));
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v5);
}
