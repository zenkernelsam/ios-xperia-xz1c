// -[FMDatabasePool inExclusiveTransaction:] @ 0x10023d310
void __cdecl -[FMDatabasePool inExclusiveTransaction:](FMDatabasePool *self, SEL a2, id a3)
{
  -[FMDatabasePool beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 0, a3);
}
