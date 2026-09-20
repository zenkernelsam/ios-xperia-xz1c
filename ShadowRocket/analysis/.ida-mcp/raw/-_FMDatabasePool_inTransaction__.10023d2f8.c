// -[FMDatabasePool inTransaction:] @ 0x10023d2f8
void __cdecl -[FMDatabasePool inTransaction:](FMDatabasePool *self, SEL a2, id a3)
{
  -[FMDatabasePool beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 0, a3);
}
