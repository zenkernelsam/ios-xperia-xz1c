// -[FMDatabase executeUpdate:values:error:] @ 0x10023a4ec
bool __cdecl -[FMDatabase executeUpdate:values:error:](FMDatabase *self, SEL a2, id a3, id a4, id *a5)
{
  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           a5,
           a4,
           0,
           0);
}
