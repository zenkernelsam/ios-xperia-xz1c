// -[DLWLoggingManager truncate] @ 0x1001b3810
void __cdecl -[DLWLoggingManager truncate](DLWLoggingManager *self, SEL a2)
{
  FMDatabaseQueue *v3; // x20
  FMDatabaseQueue *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
    -[FMDatabaseQueue inDatabase:](v4, "inDatabase:", &stru_10071D898);
    objc_release(v4);
  }
}
