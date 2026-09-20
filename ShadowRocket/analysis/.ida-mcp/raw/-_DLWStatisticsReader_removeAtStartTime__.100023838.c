// -[DLWStatisticsReader removeAtStartTime:] @ 0x100023838
void __cdecl -[DLWStatisticsReader removeAtStartTime:](DLWStatisticsReader *self, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x21
  FMDatabase *v5; // x20
  unsigned int v6; // w0
  const __CFString *v7; // x21
  DLWLogger *v8; // x22

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWPathManager statisticsPath](&OBJC_CLASS___DLWPathManager, "statisticsPath"));
  v5 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v4));
  objc_release(v4);
  if ( -[FMDatabase open](v5, "open") )
  {
    v6 = -[FMDatabase executeUpdate:](v5, "executeUpdate:", CFSTR("DELETE FROM statistics WHERE start_time = ?"), v3);
    if ( byte_100804E10 == 1 )
    {
      if ( v6 )
        v7 = CFSTR("statistics manager DELETE success");
      else
        v7 = CFSTR("statistics manager DELETE failed");
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v8, "log:format:", 3, v7);
      objc_release(v8);
    }
    -[FMDatabase close](v5, "close");
    objc_release(v5);
    v5 = 0;
  }
  objc_release(v5);
  objc_release(v3);
}
