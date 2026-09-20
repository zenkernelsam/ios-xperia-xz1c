// -[FMDatabase executeUpdate:withVAList:] @ 0x10023a518
bool __cdecl -[FMDatabase executeUpdate:withVAList:](FMDatabase *self, SEL a2, id a3, char *a4)
{
  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           0,
           0,
           0,
           a4);
}
