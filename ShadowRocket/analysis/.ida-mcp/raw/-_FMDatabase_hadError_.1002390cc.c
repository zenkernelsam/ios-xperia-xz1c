// -[FMDatabase hadError] @ 0x1002390cc
bool __cdecl -[FMDatabase hadError](FMDatabase *self, SEL a2)
{
  return (unsigned int)-[FMDatabase lastErrorCode](self, "lastErrorCode") - 1 < 0x63;
}
