// -[FMDatabaseQueue inImmediateTransaction:] @ 0x10023dda0
void __cdecl -[FMDatabaseQueue inImmediateTransaction:](FMDatabaseQueue *self, SEL a2, id a3)
{
  -[FMDatabaseQueue beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 2, a3);
}
