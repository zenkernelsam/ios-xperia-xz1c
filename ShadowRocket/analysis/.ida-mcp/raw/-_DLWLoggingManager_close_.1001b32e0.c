// -[DLWLoggingManager close] @ 0x1001b32e0
void __cdecl -[DLWLoggingManager close](DLWLoggingManager *self, SEL a2)
{
  FMDatabaseQueue *v3; // x20
  FMDatabaseQueue *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
    -[FMDatabaseQueue close](v4, "close");
    objc_release(v4);
    -[DLWLoggingManager setQueue:](self, "setQueue:", 0);
  }
}
