// -[FMDatabase executeUpdate:withParameterDictionary:] @ 0x10023a504
bool __cdecl -[FMDatabase executeUpdate:withParameterDictionary:](FMDatabase *self, SEL a2, id a3, id a4)
{
  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           0,
           0,
           a4,
           0);
}
