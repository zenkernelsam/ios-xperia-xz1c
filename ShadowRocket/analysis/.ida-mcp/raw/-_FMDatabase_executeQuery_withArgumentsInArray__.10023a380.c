// -[FMDatabase executeQuery:withArgumentsInArray:] @ 0x10023a380
id __cdecl -[FMDatabase executeQuery:withArgumentsInArray:](FMDatabase *self, SEL a2, id a3, id a4)
{
  return -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           a4,
           0,
           0,
           1);
}
