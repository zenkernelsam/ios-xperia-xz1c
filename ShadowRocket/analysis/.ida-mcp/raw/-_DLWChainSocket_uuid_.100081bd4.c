// -[DLWChainSocket uuid] @ 0x100081bd4 size=0x140
id __cdecl -[DLWChainSocket uuid](DLWChainSocket *self, SEL a2)
{
  id uuid; // x0
  id v4; // x19
  DLWTcpSocketDelegate *v5; // x20
  id v6; // x0
  NSUUID *v7; // x21
  __int64 v8; // x0
  NSUUID *v9; // x0
  id v10; // x8

  uuid = self->_uuid;
  if ( uuid )
  {
    v4 = objc_retain(uuid);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    if ( (objc_opt_respondsToSelector(v5, "uuid") & 1) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocketDelegate valueForKey:](v5, "valueForKey:", CFSTR("uuid")));
      v7 = (NSUUID *)self->_uuid;
      self->_uuid = v6;
    }
    else
    {
      if ( (objc_opt_respondsToSelector(v5, "server") & 1) != 0 )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocketDelegate valueForKey:](v5, "valueForKey:", CFSTR("server")));
        v8 = objc_opt_class(&OBJC_CLASS___DLWServer);
        if ( (objc_opt_isKindOfClass(v7, v8) & 1) != 0 )
          v9 = objc_retainAutoreleasedReturnValue(-[NSUUID uuid](v7, "uuid"));
        else
          v9 = objc_retain(v7);
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
        v9 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v7, "UUIDString"));
      }
      v10 = self->_uuid;
      self->_uuid = v9;
      objc_release(v10);
    }
    objc_release(v7);
    v4 = objc_retain(self->_uuid);
    objc_release(v5);
  }
  return objc_autoreleaseReturnValue(v4);
}