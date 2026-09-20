// -[FMDatabase executeQuery:values:error:] @ 0x10023a390
id __cdecl -[FMDatabase executeQuery:values:error:](FMDatabase *self, SEL a2, id a3, id a4, id *a5)
{
  id v7; // x0
  void *v8; // x21

  v7 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           a4,
           0,
           0,
           1));
  v8 = v7;
  if ( a5 && !v7 )
    *a5 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[FMDatabase lastError](self, "lastError")));
  return objc_autoreleaseReturnValue(v8);
}
