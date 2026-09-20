// -[FMDatabase executeUpdate:] @ 0x10023a4a4
bool __cdecl -[FMDatabase executeUpdate:](FMDatabase *self, SEL a2, id a3)
{
  char v4; // [xsp+20h] [xbp+10h] BYREF

  return -[FMDatabase executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:](
           self,
           "executeUpdate:error:withArgumentsInArray:orDictionary:orVAList:",
           a3,
           0,
           0,
           0,
           &v4);
}
