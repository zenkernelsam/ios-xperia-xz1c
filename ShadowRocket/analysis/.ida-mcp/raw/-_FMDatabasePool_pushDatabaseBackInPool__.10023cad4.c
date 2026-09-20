// -[FMDatabasePool pushDatabaseBackInPool:] @ 0x10023cad4
void __cdecl -[FMDatabasePool pushDatabaseBackInPool:](FMDatabasePool *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  _QWORD v6[5]; // [xsp+0h] [xbp-40h] BYREF
  id v7; // [xsp+28h] [xbp-18h]

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_10023CB60;
    v6[3] = &unk_1007186A0;
    v6[4] = self;
    v7 = objc_retain(v4);
    -[FMDatabasePool executeLocked:](self, "executeLocked:", v6);
    objc_release(v7);
  }
  objc_release(v5);
}
