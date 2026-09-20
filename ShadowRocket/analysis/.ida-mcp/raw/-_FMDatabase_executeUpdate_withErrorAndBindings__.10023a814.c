// -[FMDatabase executeUpdate:withErrorAndBindings:] @ 0x10023a814
bool __cdecl -[FMDatabase executeUpdate:withErrorAndBindings:](FMDatabase *self, SEL a2, id a3, id *a4)
{
  char v5; // [xsp+20h] [xbp+10h] BYREF

  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           a4,
           0,
           0,
           &v5);
}
