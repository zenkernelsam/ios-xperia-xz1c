// -[FMDatabase executeQuery:withVAList:] @ 0x10023a3f8
id __cdecl -[FMDatabase executeQuery:withVAList:](FMDatabase *self, SEL a2, id a3, char *a4)
{
  return -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           0,
           0,
           a4,
           1);
}
