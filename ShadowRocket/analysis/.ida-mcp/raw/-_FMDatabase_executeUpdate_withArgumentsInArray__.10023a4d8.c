// -[FMDatabase executeUpdate:withArgumentsInArray:] @ 0x10023a4d8
bool __cdecl -[FMDatabase executeUpdate:withArgumentsInArray:](FMDatabase *self, SEL a2, id a3, id a4)
{
  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           0,
           a4,
           0,
           0);
}
