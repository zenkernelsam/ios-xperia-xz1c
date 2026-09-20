// -[FMDatabase executeStatements:] @ 0x10023a728
bool __cdecl -[FMDatabase executeStatements:](FMDatabase *self, SEL a2, id a3)
{
  return -[FMDatabase executeStatements:withResultBlock:](self, "executeStatements:withResultBlock:", a3, 0);
}
