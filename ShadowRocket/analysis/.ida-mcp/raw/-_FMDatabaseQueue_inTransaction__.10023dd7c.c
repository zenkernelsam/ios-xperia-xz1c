// -[FMDatabaseQueue inTransaction:] @ 0x10023dd7c
void __cdecl -[FMDatabaseQueue inTransaction:](FMDatabaseQueue *self, SEL a2, id a3)
{
  -[FMDatabaseQueue beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 0, a3);
}
