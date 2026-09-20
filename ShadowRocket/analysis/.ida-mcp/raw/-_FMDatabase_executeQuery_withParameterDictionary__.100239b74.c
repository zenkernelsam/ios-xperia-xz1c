// -[FMDatabase executeQuery:withParameterDictionary:] @ 0x100239b74
id __cdecl -[FMDatabase executeQuery:withParameterDictionary:](FMDatabase *self, SEL a2, id a3, id a4)
{
  return -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
           self,
           "executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:",
           a3,
           0,
           a4,
           0,
           1);
}
