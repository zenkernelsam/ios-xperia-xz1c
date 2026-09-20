// -[DLWLoggingManager open] @ 0x1001b3098
void __cdecl -[DLWLoggingManager open](DLWLoggingManager *self, SEL a2)
{
  FMDatabaseQueue *v3; // x20
  id v4; // x21
  FMDatabaseQueue *v5; // x20
  FMDatabaseQueue *v6; // x19
  _QWORD v7[4]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager loggingPath](self, "loggingPath"));
    v5 = objc_retainAutoreleasedReturnValue(+[FMDatabaseQueue databaseQueueWithPath:](&OBJC_CLASS___FMDatabaseQueue, "databaseQueueWithPath:", v4));
    -[DLWLoggingManager setQueue:](self, "setQueue:", v5);
    objc_release(v5);
    objc_release(v4);
    objc_initWeak(&location, self);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLoggingManager queue](self, "queue"));
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_1001B31D0;
    v7[3] = &unk_10071D848;
    objc_copyWeak(&v8, &location);
    -[FMDatabaseQueue inDatabase:](v6, "inDatabase:", v7);
    objc_release(v6);
    objc_destroyWeak(&v8);
    objc_destroyWeak(&location);
  }
}
