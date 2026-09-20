// -[FMDatabasePool inDeferredTransaction:] @ 0x10023d304
void __cdecl -[FMDatabasePool inDeferredTransaction:](FMDatabasePool *self, SEL a2, id a3)
{
  -[FMDatabasePool beginTransaction:withBlock:](self, "beginTransaction:withBlock:", 1, a3);
}
