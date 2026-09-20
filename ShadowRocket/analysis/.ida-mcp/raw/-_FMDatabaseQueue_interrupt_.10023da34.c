// -[FMDatabaseQueue interrupt] @ 0x10023da34
void __cdecl -[FMDatabaseQueue interrupt](FMDatabaseQueue *self, SEL a2)
{
  id v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[FMDatabaseQueue database](self, "database"));
  objc_msgSend(v2, "interrupt");
  objc_release(v2);
}
