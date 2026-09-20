// +[DLWNetworkUsage createDatabaseIfNeeded] @ 0x100022a90
bool __cdecl +[DLWNetworkUsage createDatabaseIfNeeded](id a1, SEL a2)
{
  id v3; // x21
  FMDatabase *v4; // x19
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(+[DLWPathManager statisticsPath](&OBJC_CLASS___DLWPathManager, "statisticsPath"));
  v4 = objc_retainAutoreleasedReturnValue(+[FMDatabase databaseWithPath:](&OBJC_CLASS___FMDatabase, "databaseWithPath:", v3));
  objc_release(v3);
  if ( -[FMDatabase open](v4, "open") )
  {
    v5 = (unsigned __int8)objc_msgSend(a1, "createDatabase:", v4);
    -[FMDatabase close](v4, "close");
    objc_release(v4);
    v4 = 0;
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return v5;
}
