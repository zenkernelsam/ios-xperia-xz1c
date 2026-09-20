// -[DLWStatisticsReader truncate] @ 0x10002374c
void __cdecl -[DLWStatisticsReader truncate](DLWStatisticsReader *self, SEL a2)
{
  id v2; // x20
  FMDatabase *v3; // x19
  unsigned int v4; // w0
  const __CFString *v5; // x20
  DLWLogger *v6; // x21

  v2 = objc_retainAutoreleasedReturnValue(+[DLWPathManager statisticsPath](&OBJC_CLASS___DLWPathManager, "statisticsPath"));
  v3 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v2));
  objc_release(v2);
  if ( -[FMDatabase open](v3, "open") )
  {
    v4 = -[FMDatabase executeUpdate:](v3, "executeUpdate:", CFSTR("DELETE FROM statistics"));
    if ( byte_100804E10 == 1 )
    {
      if ( v4 )
        v5 = CFSTR("statistics manager truncate success");
      else
        v5 = CFSTR("statistics manager truncate failed");
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v6, "log:format:", 3, v5);
      objc_release(v6);
    }
    -[FMDatabase close](v3, "close");
    objc_release(v3);
    v3 = 0;
  }
  objc_release(v3);
}
