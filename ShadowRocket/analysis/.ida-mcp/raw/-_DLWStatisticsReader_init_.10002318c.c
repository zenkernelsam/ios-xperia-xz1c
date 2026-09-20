// -[DLWStatisticsReader init] @ 0x10002318c
DLWStatisticsReader *__cdecl -[DLWStatisticsReader init](DLWStatisticsReader *self, SEL a2)
{
  DLWStatisticsReader *v2; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWStatisticsReader;
  v2 = -[DLWStatisticsReader init](&v4, "init");
  if ( v2 )
    +[DLWNetworkUsage createDatabaseIfNeeded](&OBJC_CLASS___DLWNetworkUsage, "createDatabaseIfNeeded");
  return v2;
}
