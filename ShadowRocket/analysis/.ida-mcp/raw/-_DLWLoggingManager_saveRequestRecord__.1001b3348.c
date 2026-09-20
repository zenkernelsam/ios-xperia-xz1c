// -[DLWLoggingManager saveRequestRecord:] @ 0x1001b3348
void __cdecl -[DLWLoggingManager saveRequestRecord:](DLWLoggingManager *self, SEL a2, id a3)
{
  id v4; // x19
  FMDatabaseQueue *v5; // x21
  FMDatabaseQueue *v6; // x20
  id v7; // x0
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_1001B3408;
    v8[3] = &unk_10071A258;
    v9 = v4;
    v7 = objc_retain(v4);
    -[FMDatabaseQueue inDatabase:](v6, "inDatabase:", v8);
    objc_release(v6);
    objc_release(v9);
  }
  objc_release(v4);
}
