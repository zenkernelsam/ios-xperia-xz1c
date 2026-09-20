// -[FMDatabaseQueue inDeferredTransaction:] @ 0x10023dd88
void __cdecl -[FMDatabaseQueue inDeferredTransaction:](FMDatabaseQueue *self, SEL a2, id a3)
{
  -[FMDatabaseQueue beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 1, a3);
}
