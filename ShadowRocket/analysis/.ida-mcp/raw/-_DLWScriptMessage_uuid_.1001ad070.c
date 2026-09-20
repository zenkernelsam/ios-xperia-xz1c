// -[DLWScriptMessage uuid] @ 0x1001ad070
id __cdecl -[DLWScriptMessage uuid](DLWScriptMessage *self, SEL a2)
{
  NSString *id; // x0
  NSUUID *v4; // x20
  NSString *v5; // x0
  NSString *v6; // x8

  id = self->_id;
  if ( !id )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v4, "UUIDString"));
    v6 = self->_id;
    self->_id = v5;
    objc_release(v6);
    objc_release(v4);
    id = self->_id;
  }
  return objc_retainAutoreleaseReturnValue(id);
}
