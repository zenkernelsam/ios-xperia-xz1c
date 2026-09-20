// -[DLWLoggingReader truncate] @ 0x1001b3fbc
void __cdecl -[DLWLoggingReader truncate](DLWLoggingReader *self, SEL a2)
{
  NSString *v2; // x20
  FMDatabase *v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWLoggingReader path](self, "path"));
  v3 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v2));
  objc_release(v2);
  if ( -[FMDatabase open](v3, "open") )
  {
    -[FMDatabase executeUpdate:](v3, "executeUpdate:", CFSTR("DELETE FROM logging"));
    -[FMDatabase close](v3, "close");
    objc_release(v3);
    v3 = 0;
  }
  objc_release(v3);
}
