// -[FMDatabase valueData:] @ 0x10023b048
id __cdecl -[FMDatabase valueData:](FMDatabase *self, SEL a2, void *a3)
{
  const void *v4; // x19
  int v5; // w0
  NSData *v6; // x0

  v4 = sqlite3_value_blob((sqlite3_value *)a3);
  v5 = sqlite3_value_bytes((sqlite3_value *)a3);
  if ( v4 )
    v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v4, v5));
  else
    v6 = 0;
  return objc_autoreleaseReturnValue(v6);
}
