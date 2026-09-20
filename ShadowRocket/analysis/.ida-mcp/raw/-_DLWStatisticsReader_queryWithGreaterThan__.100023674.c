// -[DLWStatisticsReader queryWithGreaterThan:] @ 0x100023674
id __cdecl -[DLWStatisticsReader queryWithGreaterThan:](DLWStatisticsReader *self, SEL a2, signed __int64 a3)
{
  NSNumber *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", a3));
  v5 = objc_retainAutoreleasedReturnValue(
         -[DLWStatisticsReader executeQuery:](
           self,
           "executeQuery:",
           CFSTR("WHERE start_time > ? ORDER BY start_time ASC LIMIT 20"),
           v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
