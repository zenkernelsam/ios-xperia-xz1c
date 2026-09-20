// -[DLWConfigReader queryWithLessThan:] @ 0x10010641c
id __cdecl -[DLWConfigReader queryWithLessThan:](DLWConfigReader *self, SEL a2, signed __int64 a3)
{
  NSNumber *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", a3));
  v5 = objc_retainAutoreleasedReturnValue(
         -[DLWConfigReader executeQuery:](
           self,
           "executeQuery:",
           CFSTR("WHERE created < ? ORDER BY created DESC LIMIT 20"),
           v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
