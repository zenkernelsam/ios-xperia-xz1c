// -[FMDatabaseQueue inExclusiveTransaction:] @ 0x10023dd94
void __cdecl -[FMDatabaseQueue inExclusiveTransaction:](FMDatabaseQueue *self, SEL a2, id a3)
{
  -[FMDatabaseQueue beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 0, a3);
}
