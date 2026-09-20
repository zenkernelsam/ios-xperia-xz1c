// -[DLWXHTTPMapEntry uuid] @ 0x100032e28
NSString *__cdecl -[DLWXHTTPMapEntry uuid](DLWXHTTPMapEntry *self, SEL a2)
{
  NSString *uuid; // x0
  NSUUID *v4; // x20
  NSString *v5; // x0
  NSString *v6; // x8

  uuid = self->_uuid;
  if ( !uuid )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
    v6 = self->_uuid;
    self->_uuid = v5;
    objc_release(v6);
    objc_release(v4);
    uuid = self->_uuid;
  }
  return objc_retainAutoreleaseReturnValue(uuid);
}
