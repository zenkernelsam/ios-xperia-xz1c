// -[FMDatabasePool inImmediateTransaction:] @ 0x10023d31c
void __cdecl -[FMDatabasePool inImmediateTransaction:](FMDatabasePool *self, SEL a2, id a3)
{
  -[FMDatabasePool beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 2, a3);
}
