// -[FMDatabase prepare:] @ 0x10023a874
id __cdecl -[FMDatabase prepare:](FMDatabase *self, SEL a2, id a3)
{
  return -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           0,
           0,
           0,
           0);
}
