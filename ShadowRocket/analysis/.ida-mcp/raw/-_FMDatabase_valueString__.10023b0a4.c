// -[FMDatabase valueString:] @ 0x10023b0a4
id __cdecl -[FMDatabase valueString:](FMDatabase *self, SEL a2, void *a3)
{
  NSString *v3; // x0

  v3 = (NSString *)sqlite3_value_text((sqlite3_value *)a3);
  if ( v3 )
    v3 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v3));
  return objc_autoreleaseReturnValue(v3);
}
