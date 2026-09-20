// -[DLWServer updateAndSelect] @ 0x1000637cc
void __cdecl -[DLWServer updateAndSelect](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  NSUUID *v4; // x20
  NSString *v5; // x21
  NSDate *v6; // x20
  id v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
    -[DLWServer setUuid:](self, "setUuid:", v5);
    objc_release(v5);
    objc_release(v4);
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  -[DLWServer setUpdated:](self, "setUpdated:", v6);
  objc_release(v6);
  -[DLWServer upgrade](self, "upgrade");
  v7 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  objc_msgSend(v7, "selectServer:", self);
  objc_release(v7);
}
