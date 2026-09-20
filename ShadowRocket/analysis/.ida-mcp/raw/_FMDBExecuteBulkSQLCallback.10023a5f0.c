// _FMDBExecuteBulkSQLCallback @ 0x10023a5f0
void *__fastcall FMDBExecuteBulkSQLCallback(void *result, int a2, _QWORD *a3, _QWORD *a4)
{
  __int64 (__fastcall **v7)(id, NSMutableDictionary *); // x19
  __int64 v8; // x23
  NSMutableDictionary *v9; // x22
  NSString *v10; // x24
  NSNull *v11; // x0
  NSNull *v12; // x25
  __int64 v13; // x20

  if ( result )
  {
    v7 = objc_retainBlock(result);
    v8 = a2;
    v9 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             a2));
    if ( a2 >= 1 )
    {
      do
      {
        v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", *a4));
        if ( *a3 )
          v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:"));
        else
          v11 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
        v12 = v11;
        if ( !v11 )
          v12 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
        -[NSMutableDictionary setObject:forKey:](v9, "setObject:forKey:", v12, v10);
        objc_release(v12);
        objc_release(v10);
        ++a3;
        ++a4;
        --v8;
      }
      while ( v8 );
    }
    v13 = v7[2](v7, v9);
    objc_release(v9);
    objc_release(v7);
    return (void *)v13;
  }
  return result;
}
