// -[FMResultSet safeStringForColumn:] @ 0x100105cdc
id __cdecl -[FMResultSet safeStringForColumn:](FMResultSet *self, SEL a2, id a3)
{
  id v3; // x0
  void *v4; // x19
  __CFString *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(
         -[FMResultSet stringForColumnIndex:](
           self,
           "stringForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3)));
  v4 = v3;
  if ( v3 )
    v5 = (__CFString *)objc_retain(v3);
  else
    v5 = &stru_100735290;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
