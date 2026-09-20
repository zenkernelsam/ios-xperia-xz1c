// -[FMDatabase executeQuery:] @ 0x10023a278
id __cdecl -[FMDatabase executeQuery:](FMDatabase *self, SEL a2, id a3)
{
  char v4; // [xsp+20h] [xbp+10h] BYREF

  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
               self,
               "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
               a3,
               0,
               0,
               &v4,
               1)));
}
